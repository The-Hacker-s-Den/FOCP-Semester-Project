#pragma once
// ============================================================================
// mempool_mining.h
// Mempool, fee-ordered mining, coinbase reward, and the 2-of-3 multi-signature adoption approval
// (our consensus twist: Proof-of-Authority validators = Shelter Manager, Veterinarian, Welfare Officer).
//
// Life of a transaction:
//   create -> validate -> sign (sender) -> mempool (PENDING)
//   adoption only: collect 2 of 3 validator signatures
//   validator mines -> picks highest fee first -> coinbase reward -> block -> CONFIRMED
//   anything invalid at any stage -> REJECTED and logged with the reason
// ============================================================================

int find_user_index(unsigned long int account_number) {
	for (int i = 0; i < user_count; i++)
		if (users[i].account_number == account_number)
			return i;
	return -1;
}

bool is_validator_role(const string& role) {
	return role == "Manager" || role == "Vet" || role == "Officer";
}

TIMEE now_timestamp() {
	get_time();
	return TIMEE{ seconds, minute, hour, day, month, year };
}

// coins this account has already promised in pending (not yet mined) transfers
long long pending_outgoing(unsigned long int account_number) {
	long long total = 0;
	for (int i = 0; i < mempool_count; i++)
		if (mempool[i].tx_type == 1 && mempool[i].sender_address == account_number)
			total += (long long)mempool[i].amount + mempool[i].fee;
	return total;
}

bool mempool_add(const TRANSACTION& t) {
	if (mempool_count >= MEMPOOL_MAX) {
		cout << "Mempool is full. Transaction rejected." << endl;
		log_rejection(t.sender_address, "Mempool full (" + to_string(MEMPOOL_MAX) + " pending transactions)");
		return false;
	}
	mempool[mempool_count] = t;
	mempool_count++;
	return true;
}

void mempool_remove(int index) {
	for (int i = index; i < mempool_count - 1; i++)
		mempool[i] = mempool[i + 1];
	mempool_count--;
}

// insertion sort: highest fee first, older transaction first when fees are equal
void sort_mempool_by_fee() {
	for (int i = 1; i < mempool_count; i++) {
		TRANSACTION key = mempool[i];
		int j = i - 1;
		while (j >= 0 && (mempool[j].fee < key.fee ||
			(mempool[j].fee == key.fee && mempool[j].transaction_id > key.transaction_id))) {
			mempool[j + 1] = mempool[j];
			j--;
		}
		mempool[j + 1] = key;
	}
}

// how many DIFFERENT validators have signed this adoption with a valid signature
int count_valid_approvals(const TRANSACTION& t) {
	int valid = 0;
	for (int k = 0; k < 3; k++) {
		if (t.approver[k] == 0) continue;
		bool repeated = false;
		for (int j = 0; j < k; j++)
			if (t.approver[j] == t.approver[k]) repeated = true;
		if (repeated) continue;
		int u = find_user_index(t.approver[k]);
		if (u == -1 || !is_validator_role(users[u].role)) continue;
		if (verify_signature(approval_message(t), t.approval_sig[k], users[u].public_key)) valid++;
	}
	return valid;
}

// ---------------------------------------------------------------------------
// 1) COIN TRANSFER  ->  mempool
// ---------------------------------------------------------------------------
bool submit_coin_transaction() {
	const ACCOUNT& me = users[current_user];

	auto reject = [&](const string& why) {
		cout << "Rejected: " << why << endl;
		log_rejection(me.account_number, why);
		return false;
	};

	cout << "Enter receiver's account number: ";
	unsigned long int receiver = read_int();
	cout << "Enter amount to send: ";
	int amount = read_int();

	if (amount <= 0) return reject("Amount must be positive.");
	if (find_user_index(receiver) == -1) return reject("Receiver account " + to_string(receiver) + " not found.");
	if (receiver == me.account_number) return reject("Cannot send coins to yourself.");

	int min_fee = amount / 100;          // minimum fee = 1% of the amount, at least 1 coin
	if (min_fee < 1) min_fee = 1;
	cout << "Enter fee (minimum " << min_fee << "; higher fees are mined first): ";
	int fee = read_int();
	if (fee < min_fee) return reject("Fee " + to_string(fee) + " is below the minimum of " + to_string(min_fee) + ".");

	long long available = (long long)me.balance - pending_outgoing(me.account_number);
	if (available < (long long)amount + fee)
		return reject("Insufficient balance (available " + to_string(available) +
			" after pending transfers, needed " + to_string((long long)amount + fee) + ").");
	if (mempool_count >= MEMPOOL_MAX) return reject("Mempool is full.");

	TRANSACTION t{};
	t.transaction_id = ++last_transactions->transaction_id;
	t.sender_address = me.account_number;
	t.receiver_address = receiver;
	t.amount = amount;
	t.fee = fee;
	t.tx_type = 1;
	t.status = 0;                         // pending
	t.timestamp = now_timestamp();
	sign_transaction(t, me);

	// check our own signature with the PUBLIC key before queueing
	if (!verify_signature(tx_message(t), t.signature, me.public_key))
		return reject("Signature check failed.");

	if (!mempool_add(t)) return false;
	cout << "Transaction #" << t.transaction_id << " signed and added to the mempool (PENDING)." << endl;
	cout << "A validator must mine a block to confirm it." << endl;
	return true;
}

// ---------------------------------------------------------------------------
// 2) ADOPTION (pet transfer)  ->  PawLock check, PawMatch score, mempool, needs 2 of 3 approvals
// ---------------------------------------------------------------------------
bool submit_adoption_transaction() {
	const ACCOUNT& me = users[current_user];

	auto reject = [&](const string& why) {
		cout << "Rejected: " << why << endl;
		log_rejection(me.account_number, why);
		return false;
	};

	cout << "Enter the pet ID to transfer ownership: ";
	int pet_id = read_int();
	cout << "Enter the new owner's account number: ";
	unsigned long int new_owner = read_int();

	int pi = find_pet_index(pet_id);
	if (pi == -1) return reject("Pet ID not found.");
	if (pets[pi].owner_account != me.account_number) return reject("You do not own this pet. Transfer denied.");
	if (find_user_index(new_owner) == -1) return reject("New owner's account number not found.");
	if (new_owner == me.account_number) return reject("Cannot transfer a pet to yourself.");
	if (!can_transfer_pet(pet_id)) return reject("This pet is PawLocked. Transfer denied.");
	for (int i = 0; i < mempool_count; i++)
		if (mempool[i].tx_type == 2 && mempool[i].pet_id == pet_id)
			return reject("This pet already has a pending adoption in the mempool.");
	if (mempool_count >= MEMPOOL_MAX) return reject("Mempool is full.");

	MATCH_PROFILE profile = read_adopter_profile();
	int score = calculate_pawmatch(pets[pi], profile);
	if (score < 0) return reject("Invalid PawMatch profile.");
	cout << "PawMatch: " << score << "/100 - " << pawmatch_result(score) << endl;

	TRANSACTION t{};
	t.transaction_id = ++last_transactions->transaction_id;
	t.sender_address = me.account_number;
	t.receiver_address = new_owner;
	t.pet_id = pet_id;
	t.match_score = score;
	t.adopter_profile = profile;
	t.tx_type = 2;
	t.timestamp = now_timestamp();
	sign_transaction(t, me);

	// Below 65: recorded on the chain for review, ownership does NOT change (same behaviour as before)
	if (score < 65) {
		t.status = 2;                                   // rejected pending review
		BLOCK* b = new BLOCK();
		b->block_type = PAWMATCH_REVIEW_BLOCK;
		b->change_in_pets = pets[pi];
		b->transactions[0] = t;
		b->transaction_count = 1;
		b->additional_notes = "Adoption assessment requires review. No transfer.";
		log_rejection(me.account_number, "Adoption of pet " + to_string(pet_id) + ": PawMatch score " +
			to_string(score) + " is below 65 - sent for additional review");
		append_block_to_chain(b);
		cout << "Adoption recorded for additional review." << endl;
		cout << "Ownership remains unchanged." << endl;
		return true;
	}

	t.status = 0;
	if (!mempool_add(t)) return false;
	cout << "Adoption #" << t.transaction_id << " signed and added to the mempool (PENDING)." << endl;
	cout << "It needs " << ADOPTION_APPROVALS_NEEDED << " of 3 validator approvals (Manager / Vet / Officer)"
		<< " before it can be mined." << endl;
	return true;
}

// ---------------------------------------------------------------------------
// view mempool
// ---------------------------------------------------------------------------
void view_mempool() {
	cout << "--- Mempool (" << mempool_count << "/" << MEMPOOL_MAX << " pending) ---" << endl;
	if (mempool_count == 0) {
		cout << "Nothing is waiting to be mined." << endl;
		return;
	}
	sort_mempool_by_fee();
	for (int i = 0; i < mempool_count; i++) {
		const TRANSACTION& t = mempool[i];
		cout << "#" << t.transaction_id << " | " << (t.tx_type == 1 ? "COIN    " : "ADOPTION")
			<< " | " << t.sender_address << " -> " << t.receiver_address;
		if (t.tx_type == 1)
			cout << " | amount " << t.amount << " | fee " << t.fee;
		else
			cout << " | pet " << t.pet_id << " | PawMatch " << t.match_score << "/100 | approvals "
			<< t.approval_count << "/" << ADOPTION_APPROVALS_NEEDED;
		cout << " | PENDING" << endl;
	}
}

// ---------------------------------------------------------------------------
// validator signs a pending adoption (2-of-3 multi-signature)
// ---------------------------------------------------------------------------
void approve_adoption_menu() {
	if (current_user == -1) {
		cout << "Please log in first." << endl;
		return;
	}
	const ACCOUNT& me = users[current_user];
	if (!is_validator_role(me.role)) {
		cout << "Only the Shelter Manager, Veterinarian or Welfare Officer can approve adoptions." << endl;
		return;
	}

	bool any = false;
	cout << "Pending adoptions:" << endl;
	for (int i = 0; i < mempool_count; i++) {
		const TRANSACTION& t = mempool[i];
		if (t.tx_type != 2) continue;
		any = true;
		bool signed_by_me = false;
		for (int k = 0; k < 3; k++)
			if (t.approver[k] == me.account_number) signed_by_me = true;
		int pi = find_pet_index(t.pet_id);
		cout << "#" << t.transaction_id << " | pet " << t.pet_id
			<< (pi != -1 ? " (" + pets[pi].name + ")" : "")
			<< " | " << t.sender_address << " -> " << t.receiver_address
			<< " | PawMatch " << t.match_score << "/100 | approvals " << t.approval_count << "/"
			<< ADOPTION_APPROVALS_NEEDED << (signed_by_me ? " | you already approved" : "") << endl;
	}
	if (!any) {
		cout << "None." << endl;
		return;
	}

	cout << "Enter the transaction ID to approve (0 = back): ";
	int id = read_int();
	if (id == 0) return;

	for (int i = 0; i < mempool_count; i++) {
		TRANSACTION& t = mempool[i];
		if (t.tx_type != 2 || t.transaction_id != (unsigned long int)id) continue;

		int slot = -1;
		for (int k = 0; k < 3; k++) {
			if (t.approver[k] == me.account_number) {
				cout << "You have already approved this adoption." << endl;
				return;
			}
			if (t.approver[k] == 0 && slot == -1) slot = k;
		}
		if (slot == -1) {
			cout << "This adoption already has all signatures." << endl;
			return;
		}

		unsigned long long sig = sign_message(approval_message(t), me.private_key);
		if (!verify_signature(approval_message(t), sig, me.public_key)) {
			cout << "Signature check failed." << endl;
			return;
		}
		t.approver[slot] = me.account_number;
		t.approval_sig[slot] = sig;
		t.approval_count++;
		cout << "Approved and signed. Approvals: " << t.approval_count << "/" << ADOPTION_APPROVALS_NEEDED << endl;
		if (t.approval_count >= ADOPTION_APPROVALS_NEEDED)
			cout << "Enough approvals - a validator can now mine this adoption." << endl;
		return;
	}
	cout << "No pending adoption with that ID." << endl;
}

// ---------------------------------------------------------------------------
// mining
// ---------------------------------------------------------------------------

// one approved adoption -> its own block (type 32)
bool mine_adoption(TRANSACTION t) {
	string tag = "Adoption #" + to_string(t.transaction_id);
	int pi = find_pet_index(t.pet_id);
	int si = find_user_index(t.sender_address);
	string why = "";

	if (pi == -1 || si == -1) why = "pet or sender no longer exists";
	else if (pets[pi].owner_account != t.sender_address) why = "sender no longer owns the pet";
	else if (pets[pi].flagged) why = "pet is PawLocked (reported lost/stolen)";
	else if (!verify_signature(tx_message(t), t.signature, users[si].public_key)) why = "invalid sender signature";
	else if (count_valid_approvals(t) < ADOPTION_APPROVALS_NEEDED) why = "fewer than 2 valid validator signatures";

	if (why != "") {
		cout << tag << " rejected: " << why << endl;
		log_rejection(t.sender_address, tag + ": " + why);
		return false;
	}

	t.approval_count = count_valid_approvals(t);
	t.status = 1;                                   // confirmed
	pets[pi].owner_account = t.receiver_address;    // ownership changes now

	BLOCK* b = new BLOCK();
	b->block_type = 32;
	b->change_in_pets = pets[pi];
	b->transactions[0] = t;
	b->transaction_count = 1;
	b->additional_notes = "Pet ownership transferred for pet ID " + to_string(t.pet_id) +
		" from account " + to_string(t.sender_address) + " to account " + to_string(t.receiver_address) +
		". PawMatch " + to_string(t.match_score) + "/100. Approved by " +
		to_string(t.approval_count) + " of 3 validators.";
	append_block_to_chain(b);
	return true;
}

// up to 9 coin transfers (highest fee first) + coinbase -> one block (type 40)
bool mine_coin_batch(int miner_index) {
	sort_mempool_by_fee();

	long long* spent = new long long[user_count]();   // coins already used by each sender inside THIS block
	TRANSACTION chosen[9] = {};
	int n = 0;
	long long fees = 0;

	for (int i = 0; i < mempool_count && n < 9; ) {
		TRANSACTION t = mempool[i];
		if (t.tx_type != 1) { i++; continue; }

		int s = find_user_index(t.sender_address);
		int r = find_user_index(t.receiver_address);
		string why = "";
		if (s == -1 || r == -1) why = "sender or receiver account not found";
		else if (!verify_signature(tx_message(t), t.signature, users[s].public_key)) why = "invalid signature";
		else if (users[s].balance - spent[s] < (long long)t.amount + t.fee) why = "insufficient balance at mining time";

		if (why != "") {
			cout << "Transaction #" << t.transaction_id << " rejected: " << why << endl;
			log_rejection(t.sender_address, "Transaction #" + to_string(t.transaction_id) + ": " + why);
			mempool_remove(i);
			continue;
		}
		spent[s] += (long long)t.amount + t.fee;
		fees += t.fee;
		chosen[n] = t;
		n++;
		mempool_remove(i);       // do not advance i, the array shifted left
	}
	delete[] spent;

	if (n == 0) {
		cout << "No coin transfers to mine." << endl;
		return false;
	}

	BLOCK* b = new BLOCK();
	b->block_type = MINED_BATCH_BLOCK;

	TRANSACTION coinbase{};
	coinbase.transaction_id = ++last_transactions->transaction_id;
	coinbase.sender_address = 0;                              // coins created by the protocol
	coinbase.receiver_address = users[miner_index].account_number;
	coinbase.amount = the_block_chain.mining_reward + (int)fees;   // reward + all fees
	coinbase.fee = 0;
	coinbase.tx_type = 3;
	coinbase.status = 1;
	coinbase.timestamp = now_timestamp();
	b->transactions[0] = coinbase;

	for (int i = 0; i < n; i++) {
		chosen[i].status = 1;                                 // confirmed
		b->transactions[i + 1] = chosen[i];
	}
	b->transaction_count = n + 1;
	b->additional_notes = "Mined by account " + to_string(users[miner_index].account_number) + ": " +
		to_string(n) + " transfer(s), fees " + to_string(fees) + ", block reward " +
		to_string(the_block_chain.mining_reward) + " PAW Coins.";

	// apply the balances
	for (int i = 0; i < n; i++) {
		int s = find_user_index(chosen[i].sender_address);
		int r = find_user_index(chosen[i].receiver_address);
		users[s].balance -= chosen[i].amount + chosen[i].fee;
		users[r].balance += chosen[i].amount;
	}
	users[miner_index].balance += coinbase.amount;

	append_block_to_chain(b);
	cout << "Miner " << users[miner_index].owner_name << " earned " << coinbase.amount
		<< " PAW Coins (reward " << the_block_chain.mining_reward << " + fees " << fees << ")." << endl;
	return true;
}

void mine_menu() {
	if (current_user == -1) {
		cout << "Please log in first." << endl;
		return;
	}
	if (!is_validator_role(users[current_user].role)) {
		cout << "Proof-of-Authority: only the Shelter Manager, Veterinarian or Welfare Officer can mine blocks." << endl;
		return;
	}
	if (mempool_count == 0) {
		cout << "The mempool is empty. Nothing to mine." << endl;
		return;
	}

	int blocks = 0;

	// 1) approved adoptions, one block each
	for (int i = 0; i < mempool_count; ) {
		if (mempool[i].tx_type == 2 && mempool[i].approval_count >= ADOPTION_APPROVALS_NEEDED) {
			TRANSACTION t = mempool[i];
			mempool_remove(i);
			if (mine_adoption(t)) blocks++;
		}
		else {
			i++;
		}
	}

	// 2) coin transfers, highest fee first, with the miner's coinbase reward
	if (mine_coin_batch(current_user)) blocks++;

	cout << endl << blocks << " block(s) mined this round." << endl;
	if (mempool_count > 0)
		cout << mempool_count << " transaction(s) still pending (e.g. adoptions waiting for approvals)." << endl;

	cout << "Re-verifying the chain: ";
	verify_chain();
}
