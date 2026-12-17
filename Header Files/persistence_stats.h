#pragma once
// ============================================================================
// persistence_stats.h  
// 1. Save / load the COMPLETE state (chain, wallets, pets, mempool) to a human-readable text file.
// 2. Load-time verification (chain verifier + "pet list matches the chain" check).
// 3. Statistics & summary report.
// 4. Chain explorer (block list, block details, wallet balances, transaction history).
// 5. Avalanche demo for the report.
//
// File format: one "key value" per line, blocks between BLOCK ... ENDBLOCK. Text fields escape \n as \\n,
// so the instructor can open the file in Notepad, edit any value by hand, and load it again.
// IMPORTANT: loading ALWAYS installs the data, even if it was edited, and then runs verify_chain() so
// the verifier can show the exact block + reason. (Private keys are stored too - this is a simulation.)
// ============================================================================

// ----------------------------- small helpers ------------------------------
string save_escape(const string& s) {
	string r;
	for (size_t i = 0; i < s.size(); i++) {
		if (s[i] == '\\') r += "\\\\";
		else if (s[i] == '\n') r += "\\n";
		else if (s[i] == '\r') r += "\\r";
		else r += s[i];
	}
	return r;
}

string save_unescape(const string& s) {
	string r;
	for (size_t i = 0; i < s.size(); i++) {
		if (s[i] == '\\' && i + 1 < s.size()) {
			i++;
			if (s[i] == 'n') r += '\n';
			else if (s[i] == 'r') r += '\r';
			else r += s[i];
		}
		else {
			r += s[i];
		}
	}
	return r;
}

template <typename T>
bool to_num(const string& s, T& out) {
	istringstream ss(s);
	ss >> out;
	return !ss.fail();
}

void split_kv(const string& line, string& key, string& val) {
	size_t sp = line.find(' ');
	if (sp == string::npos) { key = line; val = ""; }
	else { key = line.substr(0, sp); val = line.substr(sp + 1); }
}

// next non-empty line; returns false at end of file
bool next_line(ifstream& in, string& line, int& ln) {
	while (getline(in, line)) {
		ln++;
		if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
		if (!line.empty()) return true;
	}
	return false;
}

// ----------------------------- writing ------------------------------------
void write_tx_fields(ostream& out, const TRANSACTION& t) {
	out << t.transaction_id << " " << t.sender_address << " " << t.receiver_address << " "
		<< t.amount << " " << t.fee << " " << t.pet_id << " " << t.match_score << " " << t.approval_count << " "
		<< t.adopter_profile.living << " " << t.adopter_profile.activity << " " << t.adopter_profile.care << " "
		<< t.adopter_profile.experience << " " << t.adopter_profile.medical << " "
		<< t.status << " " << t.tx_type << " " << t.signature;
	for (int k = 0; k < 3; k++)
		out << " " << t.approver[k] << " " << t.approval_sig[k];
	out << " " << t.timestamp.seconds << " " << t.timestamp.minute << " " << t.timestamp.hour << " "
		<< t.timestamp.day << " " << t.timestamp.month << " " << t.timestamp.year;
}

void write_account(ostream& out, const ACCOUNT& a, const string& pre) {
	out << pre << "number " << a.account_number << "\n";
	out << pre << "name " << save_escape(a.owner_name) << "\n";
	out << pre << "pub " << a.public_key << "\n";
	out << pre << "priv " << a.private_key << "\n";
	out << pre << "balance " << a.balance << "\n";
	out << pre << "role " << save_escape(a.role) << "\n";
	out << pre << "pass " << save_escape(a.password) << "\n";
}

void write_pet(ostream& out, const PET& p, const string& pre) {
	out << pre << "id " << p.pet_id << "\n";
	out << pre << "name " << save_escape(p.name) << "\n";
	out << pre << "species " << save_escape(p.species) << "\n";
	out << pre << "owner " << p.owner_account << "\n";
	out << pre << "flagged " << (p.flagged ? 1 : 0) << "\n";
	out << pre << "activity " << p.activity_level << "\n";
	out << pre << "notes " << save_escape(p.additional_notes) << "\n";
	out << pre << "living " << p.living_requirement << "\n";
	out << pre << "care " << p.care_requirement << "\n";
	out << pre << "exp " << p.experience_requirement << "\n";
	out << pre << "med " << p.medical_requirement << "\n";
}

void write_block(ostream& out, const BLOCK* b) {
	out << "BLOCK\n";
	out << "type " << b->block_type << "\n";
	out << "index " << b->index << "\n";
	out << "id " << b->block_id << "\n";
	out << "prev_id " << b->previous_block_id << "\n";
	out << "nonce " << b->nonce << "\n";
	out << "difficulty " << b->difficulty << "\n";
	out << "timestamp " << b->timestamp.seconds << " " << b->timestamp.minute << " " << b->timestamp.hour << " "
		<< b->timestamp.day << " " << b->timestamp.month << " " << b->timestamp.year << "\n";
	out << "prev_hash " << b->previous_hash << "\n";
	out << "hash " << b->hash << "\n";
	out << "merkle " << b->merkle_root << "\n";
	out << "notes " << save_escape(b->additional_notes) << "\n";
	write_account(out, b->change_in_accounts, "acct_");
	write_pet(out, b->change_in_pets, "pet_");
	out << "txcount " << b->transaction_count << "\n";
	for (int i = 0; i < b->transaction_count; i++) {
		out << "tx ";
		write_tx_fields(out, b->transactions[i]);
		out << "\n";
	}
	out << "ENDBLOCK\n";
}

bool save_all(const string& filename) {
	ofstream out(filename.c_str());
	if (!out) {
		cout << "Could not open " << filename << " for writing." << endl;
		return false;
	}

	out << "PAWCHAIN-SAVE v1\n";
	out << "DIFFICULTY " << the_block_chain.current_difficulty << "\n";
	out << "REWARD " << the_block_chain.mining_reward << "\n";
	out << "TXCOUNTER " << last_transactions->transaction_id << "\n";

	for (int i = 0; i < user_count; i++) {
		out << "USER\n";
		write_account(out, users[i], "");
		out << "END\n";
	}
	for (int i = 0; i < pet_count; i++) {
		out << "PET\n";
		write_pet(out, pets[i], "");
		out << "END\n";
	}
	for (int i = 0; i < mempool_count; i++) {
		out << "MEMPOOL_TX ";
		write_tx_fields(out, mempool[i]);
		out << "\n";
	}
	for (const BLOCK* b = the_block_chain.head_genesis_block; b != nullptr; b = b->next_block)
		write_block(out, b);

	out << "END_OF_FILE\n";
	out.close();

	cout << "Saved " << the_block_chain.block_count_chain_length << " blocks, " << user_count << " wallets, "
		<< pet_count << " pets and " << mempool_count << " pending transactions to " << filename << "." << endl;
	return true;
}

// ----------------------------- reading ------------------------------------
bool parse_tx(istringstream& ss, TRANSACTION& t) {
	ss >> t.transaction_id >> t.sender_address >> t.receiver_address >> t.amount >> t.fee
		>> t.pet_id >> t.match_score >> t.approval_count
		>> t.adopter_profile.living >> t.adopter_profile.activity >> t.adopter_profile.care
		>> t.adopter_profile.experience >> t.adopter_profile.medical
		>> t.status >> t.tx_type >> t.signature;
	for (int k = 0; k < 3; k++)
		ss >> t.approver[k] >> t.approval_sig[k];
	ss >> t.timestamp.seconds >> t.timestamp.minute >> t.timestamp.hour
		>> t.timestamp.day >> t.timestamp.month >> t.timestamp.year;
	return !ss.fail();
}

// returns 1 = field consumed, 0 = not an account field, -1 = bad number
int account_field(const string& key, const string& val, ACCOUNT& a, const string& pre) {
	if (key == pre + "number") return to_num(val, a.account_number) ? 1 : -1;
	if (key == pre + "name") { a.owner_name = save_unescape(val); return 1; }
	if (key == pre + "pub") return to_num(val, a.public_key) ? 1 : -1;
	if (key == pre + "priv") return to_num(val, a.private_key) ? 1 : -1;
	if (key == pre + "balance") return to_num(val, a.balance) ? 1 : -1;
	if (key == pre + "role") { a.role = save_unescape(val); return 1; }
	if (key == pre + "pass") { a.password = save_unescape(val); return 1; }
	return 0;
}

int pet_field(const string& key, const string& val, PET& p, const string& pre) {
	if (key == pre + "id") return to_num(val, p.pet_id) ? 1 : -1;
	if (key == pre + "name") { p.name = save_unescape(val); return 1; }
	if (key == pre + "species") { p.species = save_unescape(val); return 1; }
	if (key == pre + "owner") return to_num(val, p.owner_account) ? 1 : -1;
	if (key == pre + "flagged") { int f = 0; if (!to_num(val, f)) return -1; p.flagged = (f != 0); return 1; }
	if (key == pre + "activity") return to_num(val, p.activity_level) ? 1 : -1;
	if (key == pre + "notes") { p.additional_notes = save_unescape(val); return 1; }
	if (key == pre + "living") return to_num(val, p.living_requirement) ? 1 : -1;
	if (key == pre + "care") return to_num(val, p.care_requirement) ? 1 : -1;
	if (key == pre + "exp") return to_num(val, p.experience_requirement) ? 1 : -1;
	if (key == pre + "med") return to_num(val, p.medical_requirement) ? 1 : -1;
	return 0;
}

bool parse_account_record(ifstream& in, int& ln, ACCOUNT& a, string& err) {
	string line, key, val;
	while (next_line(in, line, ln)) {
		if (line == "END") return true;
		split_kv(line, key, val);
		if (account_field(key, val, a, "") != 1) {
			err = "line " + to_string(ln) + ": bad or unknown field '" + key + "' in a wallet record";
			return false;
		}
	}
	err = "file ended inside a wallet record";
	return false;
}

bool parse_pet_record(ifstream& in, int& ln, PET& p, string& err) {
	string line, key, val;
	while (next_line(in, line, ln)) {
		if (line == "END") return true;
		split_kv(line, key, val);
		if (pet_field(key, val, p, "") != 1) {
			err = "line " + to_string(ln) + ": bad or unknown field '" + key + "' in a pet record";
			return false;
		}
	}
	err = "file ended inside a pet record";
	return false;
}

BLOCK* parse_block(ifstream& in, int& ln, string& err) {
	BLOCK* b = new BLOCK();
	string line, key, val;
	int declared = -1, got = 0;

	while (next_line(in, line, ln)) {
		if (line == "ENDBLOCK") {
			if (declared < 0 || declared > 10 || declared != got) {
				err = "block " + to_string(b->index) + ": txcount does not match the number of transaction lines";
				delete b;
				return nullptr;
			}
			b->transaction_count = declared;
			return b;
		}
		split_kv(line, key, val);
		bool ok = true;

		if (key == "type") ok = to_num(val, b->block_type);
		else if (key == "index") ok = to_num(val, b->index);
		else if (key == "id") ok = to_num(val, b->block_id);
		else if (key == "prev_id") ok = to_num(val, b->previous_block_id);
		else if (key == "nonce") ok = to_num(val, b->nonce);
		else if (key == "difficulty") ok = to_num(val, b->difficulty);
		else if (key == "timestamp") {
			istringstream ss(val);
			ss >> b->timestamp.seconds >> b->timestamp.minute >> b->timestamp.hour
				>> b->timestamp.day >> b->timestamp.month >> b->timestamp.year;
			ok = !ss.fail();
		}
		else if (key == "prev_hash") b->previous_hash = val;
		else if (key == "hash") b->hash = val;
		else if (key == "merkle") b->merkle_root = val;
		else if (key == "notes") b->additional_notes = save_unescape(val);
		else if (key == "txcount") ok = to_num(val, declared);
		else if (key == "tx") {
			if (got >= 10) {
				err = "line " + to_string(ln) + ": a block can hold at most 10 transactions";
				delete b;
				return nullptr;
			}
			istringstream ss(val);
			ok = parse_tx(ss, b->transactions[got]);
			got++;
		}
		else {
			int r = account_field(key, val, b->change_in_accounts, "acct_");
			if (r == 0) r = pet_field(key, val, b->change_in_pets, "pet_");
			if (r == 0) {
				err = "line " + to_string(ln) + ": unknown field '" + key + "' in a block";
				delete b;
				return nullptr;
			}
			ok = (r == 1);
		}

		if (!ok) {
			err = "line " + to_string(ln) + ": bad value for '" + key + "'";
			delete b;
			return nullptr;
		}
	}
	err = "file ended inside a block";
	delete b;
	return nullptr;
}

// everything read from the file is collected here first; the live program is only touched if the
// whole file could be parsed
struct LOADED_DATA {
	BLOCK* head = nullptr;
	BLOCK* tail = nullptr;
	int block_count = 0;
	ACCOUNT* users = nullptr;
	int user_count = 0, user_capacity = 0;
	PET* pets = nullptr;
	int pet_count = 0, pet_capacity = 0;
	TRANSACTION mempool[MEMPOOL_MAX];
	int mempool_count = 0;
	int difficulty = 3;
	int reward = 50;
	unsigned long int tx_counter = 0;
};

void free_loaded(LOADED_DATA& ld) {
	BLOCK* cur = ld.head;
	while (cur != nullptr) {
		BLOCK* nx = cur->next_block;
		delete cur;
		cur = nx;
	}
	delete[] ld.users;
	delete[] ld.pets;
	ld.head = ld.tail = nullptr;
	ld.users = nullptr;
	ld.pets = nullptr;
}

bool parse_save(ifstream& in, LOADED_DATA& ld, int& ln, string& err) {
	string line, key, val;
	if (!next_line(in, line, ln) || line != "PAWCHAIN-SAVE v1") {
		err = "this is not a PawChain save file";
		return false;
	}
	while (next_line(in, line, ln)) {
		split_kv(line, key, val);

		if (key == "END_OF_FILE") return true;
		else if (key == "DIFFICULTY") { if (!to_num(val, ld.difficulty)) { err = "line " + to_string(ln) + ": bad DIFFICULTY"; return false; } }
		else if (key == "REWARD") { if (!to_num(val, ld.reward)) { err = "line " + to_string(ln) + ": bad REWARD"; return false; } }
		else if (key == "TXCOUNTER") { if (!to_num(val, ld.tx_counter)) { err = "line " + to_string(ln) + ": bad TXCOUNTER"; return false; } }
		else if (key == "USER") {
			ACCOUNT a = ACCOUNT();
			if (!parse_account_record(in, ln, a, err)) return false;
			appendd(ld.users, ld.user_count, ld.user_capacity, a);
		}
		else if (key == "PET") {
			PET p = PET();
			if (!parse_pet_record(in, ln, p, err)) return false;
			appendd(ld.pets, ld.pet_count, ld.pet_capacity, p);
		}
		else if (key == "MEMPOOL_TX") {
			TRANSACTION t{};
			istringstream ss(val);
			if (!parse_tx(ss, t)) { err = "line " + to_string(ln) + ": bad pending transaction"; return false; }
			if (ld.mempool_count >= MEMPOOL_MAX) { err = "too many pending transactions"; return false; }
			ld.mempool[ld.mempool_count] = t;
			ld.mempool_count++;
		}
		else if (key == "BLOCK") {
			BLOCK* b = parse_block(in, ln, err);
			if (b == nullptr) return false;
			if (ld.tail != nullptr) ld.tail->next_block = b;
			else ld.head = b;
			ld.tail = b;
			ld.block_count++;
		}
		else {
			err = "line " + to_string(ln) + ": unknown line '" + key + "'";
			return false;
		}
	}
	err = "the file ends early (no END_OF_FILE line) - it is incomplete";
	return false;
}

// the pet list is NOT inside a block hash, so check it against the last block that mentions each pet
bool verify_pets_against_chain() {
	bool ok = true;
	for (int i = 0; i < pet_count; i++) {
		const BLOCK* last = nullptr;
		for (const BLOCK* b = the_block_chain.head_genesis_block; b != nullptr; b = b->next_block) {
			int t = b->block_type;
			if ((t == 4 || t == 32 || t == 33 || t == PAWLOCK_REPORT_BLOCK || t == PAWLOCK_UNLOCK_BLOCK ||
				t == PAWMATCH_REVIEW_BLOCK) && b->change_in_pets.pet_id == pets[i].pet_id)
				last = b;
		}
		if (last == nullptr) {
			cout << "Pet ID " << pets[i].pet_id << " has no registration block on the chain!" << endl;
			ok = false;
			continue;
		}
		const PET& c = last->change_in_pets;
		const PET& p = pets[i];
		string what = "";
		if (c.owner_account != p.owner_account) what += " owner";
		if (c.flagged != p.flagged) what += " flagged";
		if (c.name != p.name) what += " name";
		if (c.species != p.species) what += " species";
		if (c.activity_level != p.activity_level) what += " activity";
		if (c.additional_notes != p.additional_notes) what += " notes";
		if (c.living_requirement != p.living_requirement || c.care_requirement != p.care_requirement ||
			c.experience_requirement != p.experience_requirement || c.medical_requirement != p.medical_requirement)
			what += " requirements";
		if (what != "") {
			cout << "Pet ID " << p.pet_id << " does not match the chain (last recorded in block " << last->index
				<< "). Changed field(s):" << what << endl;
			ok = false;
		}
	}
	if (ok) cout << "Pet list matches the chain." << endl;
	return ok;
}

bool load_all(const string& filename) {
	ifstream in(filename.c_str());
	if (!in) {
		cout << "Could not open " << filename << ". Save first (option 13)." << endl;
		return false;
	}

	LOADED_DATA ld;
	int ln = 0;
	string err;
	if (!parse_save(in, ld, ln, err) || ld.block_count == 0) {
		if (err == "") err = "the file contains no blocks";
		cout << "Load failed - " << err << endl;
		free_loaded(ld);
		return false;
	}
	in.close();

	// ---- install the loaded data in place of the running program's data ----
	BLOCK* cur = the_block_chain.head_genesis_block;
	while (cur != nullptr) {
		BLOCK* nx = cur->next_block;
		delete cur;
		cur = nx;
	}
	delete[] users;
	delete[] pets;

	the_block_chain.head_genesis_block = ld.head;
	the_block_chain.tail_last_block = ld.tail;
	the_block_chain.block_count_chain_length = ld.block_count;
	the_block_chain.current_difficulty = ld.difficulty;
	the_block_chain.mining_reward = ld.reward;

	users = ld.users;
	user_count = ld.user_count;
	user_capacity = ld.user_capacity;
	number_of_users = user_count;
	pets = ld.pets;
	pet_count = ld.pet_count;
	pet_capacity = ld.pet_capacity;

	mempool_count = ld.mempool_count;
	for (int i = 0; i < mempool_count; i++)
		mempool[i] = ld.mempool[i];
	last_transactions->transaction_id = ld.tx_counter;
	current_user = -1;          // everybody has to log in again

	// the live program now owns these, so do not free them in ld
	ld.head = ld.tail = nullptr;
	ld.users = nullptr;
	ld.pets = nullptr;

	cout << "Loaded " << the_block_chain.block_count_chain_length << " blocks, " << user_count << " wallets, "
		<< pet_count << " pets and " << mempool_count << " pending transactions from " << filename << "." << endl;
	cout << "\nVerifying the loaded chain..." << endl << endl;
	bool chain_ok = verify_chain();
	bool pets_ok = verify_pets_against_chain();
	if (chain_ok && pets_ok)
		cout << "\nLoaded data is consistent." << endl;
	else
		cout << "\nWARNING: the loaded file has been modified. See the report above." << endl;
	return true;     // file was read; verification result is printed above
}

// ============================================================================
// STATISTICS & SUMMARY REPORT
// ============================================================================
void statistics_report() {
	int confirmed = 0, review = 0;
	long long fees = 0, rewards = 0;
	for (const BLOCK* b = the_block_chain.head_genesis_block; b != nullptr; b = b->next_block) {
		for (int i = 0; i < b->transaction_count; i++) {
			const TRANSACTION& t = b->transactions[i];
			if (t.tx_type == 3) { rewards += t.amount; continue; }     // coinbase
			if (t.status == 1) { confirmed++; fees += t.fee; }
			else if (t.status == 2) review++;
		}
	}

	int richest = -1;
	for (int i = 0; i < user_count; i++)
		if (richest == -1 || users[i].balance > users[richest].balance)
			richest = i;

	cout << "\n=========== PAWCHAIN SESSION REPORT ===========" << endl;
	cout << "Blocks in chain:                 " << the_block_chain.block_count_chain_length << endl;
	cout << "Blocks mined this session:       " << blocks_mined << endl;
	cout << "Total hash attempts:             " << total_attempts << endl;
	if (blocks_mined > 0) {
		cout << "Average attempts per block:      " << total_attempts / blocks_mined << endl;
		cout << "Average mining time:             " << total_mining_ms / blocks_mined << " ms" << endl;
	}
	else {
		cout << "Average mining time:             (no blocks mined yet)" << endl;
	}
	cout << "Confirmed transactions on chain: " << confirmed << endl;
	cout << "Adoptions sent for review:       " << review << endl;
	cout << "Pending in mempool:              " << mempool_count << endl;
	cout << "Total fees collected:            " << fees << " PAW Coins" << endl;
	cout << "Total mining rewards paid:       " << rewards << " PAW Coins (includes fees)" << endl;
	if (richest != -1)
		cout << "Richest wallet:                  " << users[richest].owner_name << " (account "
		<< users[richest].account_number << ") with " << users[richest].balance << " PAW Coins" << endl;

	cout << "Rejected transactions:           " << reject_count << endl;
	int shown = (reject_count < REJECT_LOG_MAX) ? reject_count : REJECT_LOG_MAX;
	for (int i = 0; i < shown; i++)
		cout << "   " << i + 1 << ". [account " << reject_senders[i] << "] " << reject_reasons[i] << endl;
	cout << "===============================================" << endl;
}

// ============================================================================
// CHAIN EXPLORER
// ============================================================================
string block_type_name(int type) {
	if (type == 0) return "Genesis";
	if (type == 1) return "Account created";
	if (type == 4) return "Pet registered";
	if (type == 31) return "Coin transfer";
	if (type == 32) return "Adoption (2/3 approved)";
	if (type == 33) return "Pet details changed";
	if (type == 34) return "Password changed";
	if (type == MINED_BATCH_BLOCK) return "Mined block (coinbase + transfers)";
	if (type == PAWLOCK_REPORT_BLOCK) return "PawLock: pet FLAGGED";
	if (type == PAWLOCK_UNLOCK_BLOCK) return "PawLock: pet UNLOCKED";
	if (type == PAWMATCH_REVIEW_BLOCK) return "PawMatch: sent for review";
	return "Unknown";
}

void print_tx_line(const TRANSACTION& t) {
	cout << "    #" << t.transaction_id << " ";
	if (t.tx_type == 3)
		cout << "COINBASE reward " << t.amount << " PAW Coins -> account " << t.receiver_address;
	else if (t.tx_type == 1)
		cout << "COIN " << t.sender_address << " -> " << t.receiver_address << " amount " << t.amount
		<< " fee " << t.fee;
	else
		cout << "ADOPTION pet " << t.pet_id << " " << t.sender_address << " -> " << t.receiver_address
		<< " PawMatch " << t.match_score << "/100 approvals " << t.approval_count;
	cout << " | status " << (t.status == 1 ? "CONFIRMED" : (t.status == 2 ? "REJECTED/REVIEW" : "PENDING"));
	if (t.tx_type != 3) cout << " | signature " << t.signature;
	cout << endl;
}

// extra lines view_blockchain() does not print (mined blocks, PawLock events, approvals)
void print_special_block_info(const BLOCK* b) {
	if (b->block_type == MINED_BATCH_BLOCK) {
		for (int i = 0; i < b->transaction_count; i++) print_tx_line(b->transactions[i]);
	}
	else if (b->block_type == PAWLOCK_REPORT_BLOCK || b->block_type == PAWLOCK_UNLOCK_BLOCK) {
		cout << "PawLock: pet ID " << b->change_in_pets.pet_id << " (" << b->change_in_pets.name << ") is now "
			<< (b->block_type == PAWLOCK_REPORT_BLOCK ? "FLAGGED" : "UNLOCKED")
			<< " - action by account " << b->change_in_accounts.account_number
			<< " (" << b->change_in_accounts.role << ")" << endl;
	}
	else if (b->block_type == 32) {
		for (int i = 0; i < b->transaction_count; i++) print_tx_line(b->transactions[i]);
	}
}

void print_block_details(const BLOCK* b) {
	cout << "\n=== Block " << b->index << " : " << block_type_name(b->block_type) << " ===" << endl;
	cout << "Block ID:      " << b->block_id << " (previous " << b->previous_block_id << ")" << endl;
	cout << "Time:          " << b->timestamp.day << "/" << b->timestamp.month << "/" << b->timestamp.year << " "
		<< b->timestamp.hour << ":" << b->timestamp.minute << ":" << b->timestamp.seconds << endl;
	cout << "Previous hash: " << b->previous_hash << endl;
	cout << "Hash:          " << b->hash << endl;
	cout << "Merkle root:   " << b->merkle_root << endl;
	cout << "Nonce / diff:  " << b->nonce << " / " << b->difficulty << endl;
	cout << "Notes:         " << b->additional_notes << endl;
	cout << "Transactions:  " << b->transaction_count << endl;
	for (int i = 0; i < b->transaction_count; i++) print_tx_line(b->transactions[i]);
	if (b->block_type == 1)
		cout << "Account: " << b->change_in_accounts.owner_name << " (" << b->change_in_accounts.account_number
		<< "), role " << b->change_in_accounts.role << ", starting balance " << b->change_in_accounts.balance << endl;
	if (b->block_type == 4 || b->block_type == 32 || b->block_type == 33 ||
		b->block_type == PAWLOCK_REPORT_BLOCK || b->block_type == PAWLOCK_UNLOCK_BLOCK ||
		b->block_type == PAWMATCH_REVIEW_BLOCK)
		cout << "Pet: ID " << b->change_in_pets.pet_id << " " << b->change_in_pets.name << " ("
		<< b->change_in_pets.species << "), owner " << b->change_in_pets.owner_account
		<< ", " << (b->change_in_pets.flagged ? "FLAGGED" : "OK") << endl;
}

void chain_explorer_menu() {
	int choice;
	do {
		cout << "\n--- Chain Explorer ---" << endl;
		cout << "1. Block list" << endl;
		cout << "2. Block details" << endl;
		cout << "3. Wallet balances" << endl;
		cout << "4. Transaction history of an account" << endl;
		cout << "0. Back" << endl;
		cout << "Choice: ";
		choice = read_int();

		if (choice == 1) {
			for (const BLOCK* b = the_block_chain.head_genesis_block; b != nullptr; b = b->next_block)
				cout << "Block " << b->index << " | " << block_type_name(b->block_type) << " | "
				<< b->transaction_count << " tx | " << b->hash.substr(0, 12) << "..." << endl;
		}
		else if (choice == 2) {
			cout << "Block number (0 to " << the_block_chain.block_count_chain_length - 1 << "): ";
			int n = read_int();
			BLOCK* b = get_block(n);
			if (n < 0 || b == nullptr) cout << "No such block." << endl;
			else print_block_details(b);
		}
		else if (choice == 3) {
			for (int i = 0; i < user_count; i++)
				cout << users[i].account_number << " | " << users[i].owner_name << " | " << users[i].role
				<< " | " << users[i].balance << " PAW Coins" << endl;
		}
		else if (choice == 4) {
			cout << "Account number: ";
			unsigned long int acct = read_int();
			bool found = false;
			for (const BLOCK* b = the_block_chain.head_genesis_block; b != nullptr; b = b->next_block) {
				for (int i = 0; i < b->transaction_count; i++) {
					const TRANSACTION& t = b->transactions[i];
					if (t.sender_address == acct || t.receiver_address == acct) {
						cout << "Block " << b->index << ": ";
						print_tx_line(t);
						found = true;
					}
				}
			}
			if (!found) cout << "No transactions found for that account." << endl;
		}
	} while (choice != 0);
}

// ============================================================================
// AVALANCHE DEMO (for the report: one changed character flips about half of the 64 output bits)
// ============================================================================
int hex_digit_value(char c) {
	return (c >= '0' && c <= '9') ? (c - '0') : (c - 'a' + 10);
}

int hex_bit_difference(const string& a, const string& b) {
	int diff = 0;
	for (size_t i = 0; i < a.size() && i < b.size(); i++) {
		int x = hex_digit_value(a[i]) ^ hex_digit_value(b[i]);
		while (x) { diff += x & 1; x >>= 1; }
	}
	return diff;
}

void show_avalanche(const string& a, const string& b) {
	string ha = paw_hash(a), hb = paw_hash(b);
	int diff = hex_bit_difference(ha, hb);
	cout << "\"" << a << "\"  ->  " << ha << endl;
	cout << "\"" << b << "\"  ->  " << hb << endl;
	cout << diff << " of 64 bits differ (" << diff * 100 / 64 << "%)" << endl << endl;
}

void avalanche_menu() {
	cout << "--- PAWHash avalanche demo ---" << endl << endl;
	show_avalanche("Pawchain adoption 1", "Pawchain adoption 2");
	show_avalanche("Pet ID 7 owner 1234", "Pet ID 7 owner 1235");
	show_avalanche("Transfer 100 PAW Coins", "Transfer 101 PAW Coins");

	cout << "Type your own text (its last character will be changed by one): ";
	string text;
	getline(cin >> ws, text);
	if (text.empty()) return;
	string changed = text;
	changed[changed.size() - 1] = changed[changed.size() - 1] + 1;
	show_avalanche(text, changed);
}
