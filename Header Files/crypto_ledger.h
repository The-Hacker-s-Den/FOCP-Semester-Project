#pragma once
const unsigned long long SIG_P = 2147483647ULL;
const unsigned long long SIG_G = 7ULL;
const unsigned long long SIG_Q = 2147483646ULL;   // p - 1

unsigned long long mod_mul(unsigned long long a, unsigned long long b, unsigned long long m) {
	return (a % m) * (b % m) % m;       // both < 2^31, so the product fits in 64 bits
}

unsigned long long mod_pow(unsigned long long base, unsigned long long exp, unsigned long long mod) {
	unsigned long long result = 1;
	base %= mod;
	while (exp > 0) {
		if (exp & 1) result = mod_mul(result, base, mod);
		base = mod_mul(base, base, mod);
		exp >>= 1;
	}
	return result;
}

// turns the 16-hex-digit PAWHash of some text into a number below `mod`
unsigned long long hash_to_number(const string& text, unsigned long long mod) {
	string h = paw_hash(text);
	unsigned long long v = 0;
	for (size_t i = 0; i < h.size(); i++) {
		char c = h[i];
		int digit = (c >= '0' && c <= '9') ? (c - '0') : (c - 'a' + 10);
		v = v * 16 + digit;
	}
	return v % mod;
}

unsigned long long random_30_bits() {
	return ((unsigned long long)(rand() & 32767) << 15) | (unsigned long long)(rand() & 32767);
}

void generate_keypair(int& private_key, int& public_key) {
	unsigned long long x = 1000 + random_30_bits();          // private key
	private_key = static_cast<int>(x);
	public_key = static_cast<int>(mod_pow(SIG_G, x, SIG_P)); // public key y = g^x mod p
}

unsigned long long sign_message(const string& msg, int private_key) {
	unsigned long long x = static_cast<unsigned long long>(private_key);
	unsigned long long k = 1 + random_30_bits();             // one-time secret
	unsigned long long r = mod_pow(SIG_G, k, SIG_P);
	unsigned long long e = hash_to_number(to_string(r) + "|" + msg, SIG_Q);
	unsigned long long s = (k + mod_mul(x, e, SIG_Q)) % SIG_Q;
	return (e << 32) | s;                                    // pack (e, s) into one number
}

bool verify_signature(const string& msg, unsigned long long sig, int public_key) {
	if (sig == 0 || public_key <= 0)
		return false;
	unsigned long long e = sig >> 32;
	unsigned long long s = sig & 0xFFFFFFFFULL;
	if (e >= SIG_Q || s >= SIG_Q)
		return false;
	unsigned long long y = static_cast<unsigned long long>(public_key);
	// y^(-e) = y^(q - e) because y^q = 1
	unsigned long long r = mod_mul(mod_pow(SIG_G, s, SIG_P), mod_pow(y, SIG_Q - e, SIG_P), SIG_P);
	return e == hash_to_number(to_string(r) + "|" + msg, SIG_Q);
}

// The exact text the SENDER signs. (status / approvals are NOT part of it, they change later.)
string tx_message(const TRANSACTION& t) {
	return to_string(t.transaction_id) + "," + to_string(t.sender_address) + "," +
		to_string(t.receiver_address) + "," + to_string(t.amount) + "," + to_string(t.fee) + "," +
		to_string(t.pet_id) + "," + to_string(t.match_score) + "," + to_string(t.tx_type) + "," +
		profile_to_string(t.adopter_profile);
}

// The text a VALIDATOR signs when approving an adoption.
string approval_message(const TRANSACTION& t) {
	return "APPROVE|" + tx_message(t);
}

void sign_transaction(TRANSACTION& t, const ACCOUNT& sender) {
	t.signature = sign_message(tx_message(t), sender.private_key);
}

// writes one "account created" block for users[user_index] (used for the 3 starting wallets)
void add_account_block(int user_index) {
	BLOCK* b = new BLOCK();
	b->block_type = 1;
	b->change_in_accounts = users[user_index];
	b->change_in_accounts.private_key = 0;    // never store on the chain
	b->change_in_accounts.password = "";      // never store on the chain
	append_block_to_chain(b);
}

// ============================================================================
// LEDGER REPLAY  - spec checks (e) every signature valid, (f) no negative balance / double spend.
// Walks the chain from genesis, rebuilds every balance from the blocks alone, and stops at the
// FIRST problem, printing the exact block and the reason.
// ============================================================================
bool verify_ledger() {
	int cap = user_count + 8;
	unsigned long int* acc = new unsigned long int[cap];   // replayed accounts
	int* pub = new int[cap];
	long long* bal = new long long[cap];
	string* role = new string[cap];
	int cnt = 0;

	unsigned long int* seen = nullptr;                      // transaction ids already used
	int seen_count = 0, seen_capacity = 0;
	bool ok = true;

	auto find_acc = [&](unsigned long int a) -> int {
		for (int i = 0; i < cnt; i++)
			if (acc[i] == a) return i;
		return -1;
	};
	auto is_validator = [&](int i) -> bool {
		return role[i] == "Manager" || role[i] == "Vet" || role[i] == "Officer";
	};
	auto fail = [&](const BLOCK* blk, const string& why) {
		cout << "Block " << blk->index << ": " << why << endl;
		ok = false;
	};

	for (const BLOCK* b = the_block_chain.head_genesis_block; b != nullptr && ok; b = b->next_block) {

		// ---- account creation: this is where a balance is born ----
		if (b->block_type == 1) {
			const ACCOUNT& a = b->change_in_accounts;
			if (find_acc(a.account_number) != -1) fail(b, "account " + to_string(a.account_number) + " was created twice");
			else if (cnt >= cap) fail(b, "too many account blocks");
			else if (a.balance < 0) fail(b, "account created with a negative balance");
			else {
				acc[cnt] = a.account_number;
				pub[cnt] = a.public_key;
				bal[cnt] = a.balance;
				role[cnt] = a.role;
				cnt++;
			}
			continue;
		}

		bool coin_block = (b->block_type == 31 || b->block_type == MINED_BATCH_BLOCK);
		bool pet_block = (b->block_type == 32 || b->block_type == PAWMATCH_REVIEW_BLOCK);
		if (!coin_block && !pet_block)
			continue;

		long long fees_in_block = 0;
		if (b->block_type == MINED_BATCH_BLOCK)
			for (int i = 1; i < b->transaction_count; i++)
				fees_in_block += b->transactions[i].fee;
		int last_fee = 2147483647;      // used to check "highest fee first"

		for (int i = 0; i < b->transaction_count && ok; i++) {
			const TRANSACTION& t = b->transactions[i];
			string id = "transaction #" + to_string(t.transaction_id);

			// ---- double-spend / replay: an id may only ever appear once ----
			bool duplicate = false;
			for (int k = 0; k < seen_count; k++)
				if (seen[k] == t.transaction_id) duplicate = true;
			if (duplicate) { fail(b, id + " appears more than once (double-spend / replay)"); break; }
			appendd(seen, seen_count, seen_capacity, t.transaction_id);

			// ---- coinbase (mining reward) ----
			if (t.tx_type == 3) {
				int r = find_acc(t.receiver_address);
				if (b->block_type != MINED_BATCH_BLOCK || i != 0)
					fail(b, id + ": a coinbase is only allowed as the first transaction of a mined block");
				else if (t.sender_address != 0 || t.fee != 0)
					fail(b, id + ": coinbase must have sender 0 and fee 0");
				else if (r == -1 || !is_validator(r))
					fail(b, id + ": block reward must go to an authorised validator (Proof-of-Authority)");
				else if (t.amount != the_block_chain.mining_reward + fees_in_block)
					fail(b, id + ": wrong coinbase amount (should be reward + fees = " +
						to_string(the_block_chain.mining_reward + fees_in_block) + ")");
				else
					bal[r] += t.amount;
				continue;
			}

			int s = find_acc(t.sender_address);
			int r = find_acc(t.receiver_address);

			// ---- coin transfer ----
			if (coin_block) {
				if (t.tx_type != 1) fail(b, id + ": wrong transaction type for a coin block");
				else if (s == -1) fail(b, id + ": sender account does not exist");
				else if (r == -1) fail(b, id + ": receiver account does not exist");
				else if (s == r) fail(b, id + ": self-transfer is not allowed");
				else if (t.amount <= 0) fail(b, id + ": amount must be positive");
				else if (t.fee < 0) fail(b, id + ": fee cannot be negative");
				else if (t.status != 1) fail(b, id + ": transaction inside a block is not marked confirmed");
				else if (t.fee > last_fee) fail(b, id + ": transactions are not ordered highest fee first");
				else if (!verify_signature(tx_message(t), t.signature, pub[s]))
					fail(b, id + ": INVALID SIGNATURE - the data was changed after the sender signed it");
				else if (bal[s] < (long long)t.amount + t.fee)
					fail(b, id + ": sender balance would go negative (overdraft / double-spend)");
				else {
					last_fee = t.fee;
					bal[s] -= (long long)t.amount + t.fee;
					bal[r] += t.amount;
				}
			}
			// ---- pet adoption / review record ----
			else {
				if (t.tx_type != 2) fail(b, id + ": wrong transaction type for an adoption block");
				else if (s == -1 || r == -1) fail(b, id + ": sender or receiver account does not exist");
				else if (!verify_signature(tx_message(t), t.signature, pub[s]))
					fail(b, id + ": INVALID SIGNATURE on the adoption request");
				else if (b->block_type == 32) {
					int valid = 0;
					for (int k = 0; k < 3; k++) {
						if (t.approver[k] == 0) continue;
						bool repeated = false;
						for (int j = 0; j < k; j++)
							if (t.approver[j] == t.approver[k]) repeated = true;
						if (repeated) continue;
						int v = find_acc(t.approver[k]);
						if (v == -1 || !is_validator(v)) continue;
						if (verify_signature(approval_message(t), t.approval_sig[k], pub[v])) valid++;
					}
					if (valid < ADOPTION_APPROVALS_NEEDED)
						fail(b, id + ": only " + to_string(valid) + " valid validator approval(s), " +
							to_string(ADOPTION_APPROVALS_NEEDED) + " of 3 required (2/3 multi-signature rule)");
				}
			}
		}
	}

	// ---- finally: live wallet balances must equal the replayed ones ----
	for (int u = 0; u < user_count && ok; u++) {
		int i = find_acc(users[u].account_number);
		if (i == -1) {
			cout << "Ledger: wallet " << users[u].account_number << " has no account-creation block on the chain." << endl;
			ok = false;
		}
		else if (bal[i] != users[u].balance) {
			cout << "Ledger: wallet " << users[u].account_number << " (" << users[u].owner_name << ") shows "
				<< users[u].balance << " PAW Coins but the chain says " << bal[i] << "." << endl;
			ok = false;
		}
	}

	delete[] acc;
	delete[] pub;
	delete[] bal;
	delete[] role;
	delete[] seen;
	return ok;
}

// ============================================================================
// TAMPER A TRANSACTION (menu option 18)
// Attack 1: change an amount, nothing else        -> hash + Merkle + ledger catch it
// Attack 2: change an amount, then recompute the Merkle root and RE-MINE the block (smart attacker)
//           -> hashes of this block look fine, but the NEXT block no longer links, and the
//              sender's signature no longer matches. This is why we have signatures.
// ============================================================================
void tamper_transaction_demo() {
	cout << "Blocks that contain transactions:" << endl;
	bool any = false;
	for (const BLOCK* b = the_block_chain.head_genesis_block; b != nullptr; b = b->next_block) {
		if (b->transaction_count > 0) {
			cout << "  Block " << b->index << " (" << b->transaction_count << " transaction(s))" << endl;
			any = true;
		}
	}
	if (!any) {
		cout << "No block has transactions yet. Send some coins and mine a block first." << endl;
		return;
	}

	cout << "Block number to attack: ";
	int n = read_int();
	BLOCK* target = get_block(n);
	if (target == nullptr || target->transaction_count == 0) {
		cout << "That block has no transactions." << endl;
		return;
	}

	int ti = 0;
	if (target->transaction_count > 1) {
		cout << "Which transaction (0 to " << target->transaction_count - 1 << "; 0 is the coinbase reward): ";
		ti = read_int();
		if (ti < 0 || ti >= target->transaction_count) {
			cout << "Invalid transaction number." << endl;
			return;
		}
	}

	cout << "Attack type:" << endl;
	cout << "1. Change the amount only" << endl;
	cout << "2. Change the amount, recompute Merkle root and re-mine the block" << endl;
	int attack = read_int();
	if (attack != 1 && attack != 2) {
		cout << "Invalid attack." << endl;
		return;
	}

	cout << "\nBefore the attack:" << endl;
	verify_chain();

	BLOCK backup = *target;                       // copy so we can undo
	TRANSACTION& t = target->transactions[ti];
	cout << "Original amount: " << t.amount << endl;
	cout << "New amount: ";
	t.amount = read_int();

	if (attack == 2) {
		target->merkle_root = compute_merkle_root(*target);
		mine_block(target);                       // attacker redoes the proof-of-work
	}

	cout << "\nAfter the attack - verifier output:" << endl;
	verify_chain();

	cout << "Undo the attack and restore the block? (y/n): ";
	char c;
	cin >> c;
	if (c == 'y' || c == 'Y') {
		*target = backup;
		cout << "\nRestored:" << endl;
		verify_chain();
	}
}
