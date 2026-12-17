#include<iostream>
#include<ctime>
#include<chrono>
#include<string>
#include<cstdlib>
#include<windows.h>
#include<sstream>
#include<iomanip>
#include<limits>
#include<algorithm>
using namespace std;

struct ACCOUNT {
	unsigned long int account_number;
	string owner_name;
	int public_key;
	int private_key;
	int balance;
	string role;
	string password;
};

struct TIMEE {
	int seconds;
	int minute;
	int hour;
	int day;
	int month;
	int year;
};


struct MATCH_PROFILE {
	int living = 0;
	int activity = 0;
	int care = 0;
	int experience = 0;
	int medical = 0;
};

struct TRANSACTION {
	unsigned long int transaction_id;
	unsigned long int sender_address;
	unsigned long int receiver_address;
	int amount;
	int fee;
	TIMEE timestamp;
	char signature_status;
	int pet_id;
	int match_score;
	int approval_count;
	MATCH_PROFILE adopter_profile;
};

struct PET {
	int pet_id;
	string name;
	string species;
	unsigned long int owner_account;
	bool flagged;
	int activity_level;
	string additional_notes;
	int living_requirement = 1;
	int care_requirement = 1;
	int experience_requirement = 1;
	int medical_requirement = 1;
};

struct BLOCK {
	int block_type; //1 for account creation etc. same as main menu
	unsigned long int index;
	unsigned long int block_id;
	unsigned long int previous_block_id;
	string additional_notes;
	int nonce;
	int difficulty;
	ACCOUNT change_in_accounts;
	PET change_in_pets;
	TRANSACTION transactions[10];
	int transaction_count;
	int transaction_hash[10];
	TIMEE timestamp;
	string previous_hash;
	string hash;
	string merkle_root;
	BLOCK* next_block;
};

struct BLOCKCHAIN {
	BLOCK* head_genesis_block;
	BLOCK* tail_last_block;
	int block_count_chain_length;
	int current_difficulty;
	int mining_reward;
};
/*
vector <ACCOUNT> users;
vector <TRANSACTION> transactions;
vector <BLOCK> blocks;
vector <PET> pets;


*/

bool first_run = true;
unsigned int number_of_users = 0;
int hour, minute, seconds, day, month, year;
int main_menu_choice;

int current_user = -1;   // -1 means nobody is logged in
unsigned long long total_attempts = 0;
int blocks_mined = 0;
double total_mining_ms = 0;
const int PAWLOCK_REPORT_BLOCK = 90;
const int PAWLOCK_UNLOCK_BLOCK = 91;
const int PAWMATCH_REVIEW_BLOCK = 92;


BLOCKCHAIN the_block_chain;
TRANSACTION* last_transactions = new TRANSACTION();
PET* last_pet_info_change = new PET();

ACCOUNT* users = nullptr;
int user_count = 0;
int user_capacity = 0;

PET* pets = nullptr;
int pet_count = 0;
int pet_capacity = 0;

template <typename anything>
void appendd(anything*& arr, int& count, int& capacity, const anything& item) {
	if (count == capacity) {
		int new_capacity = (capacity == 0) ? 4 : capacity * 2;
		anything* bigger = new anything[new_capacity]();

		for (int i = 0; i < count; i++)
			bigger[i] = arr[i];

		delete[] arr;          // delete[] on nullptr is safe
		arr = bigger;
		capacity = new_capacity;
	}
	arr[count] = item;
	count++;
}
int main_menu();
int fullscreen();
int welcome();
int initialize_blockchain();
int get_time();
bool account_number_exists(unsigned long int number);
void create_account(string name, int starting_balance);
int initialize_accounts();
int read_int();
void register_user();
int login();
int make_transaction();
int transaction_type;
void register_pet();
void view_pets();
const int welcome_image_height = 35, welcome_image_width = 70;
int welcome_image[welcome_image_height][welcome_image_width][3];
int initialize_welcome_image();
int display_welcome_image();
string compute_merkle_root(const BLOCK& b);
string paw_hash(string data);
string block_to_string(const BLOCK& b);
void add_block(int main_menu_choice);
bool verify_chain();
void view_blockchain();
void tamper_demo();
void free_all_memory();
void avalanche_demo();
bool meets_difficulty(const string& h, int difficulty);
void mine_block(BLOCK* b);
void pawlock_menu();
int find_pet_index(int pet_id);
bool can_transfer_pet(int pet_id);
bool update_pawlock(int pet_id, bool flag, const string& reason);
void append_block_to_chain(BLOCK* b);
bool verify_pawlock_event(const BLOCK& b);

int read_match_level(const string& prompt);
MATCH_PROFILE read_adopter_profile();
int calculate_pawmatch(const PET& p, const MATCH_PROFILE& adopter);
string pawmatch_result(int score);
string profile_to_string(const MATCH_PROFILE& profile);
bool verify_pawmatch_record(const BLOCK& b);

int main() {
	fullscreen();
	system("cls");

	if (first_run == true) {
		welcome();
		initialize_blockchain();
		first_run = false;
	}
	do {
		system("cls");
		welcome();
		main_menu_choice = main_menu();
		if (main_menu_choice == 1) {
			cout << "Create Account selected." << endl;
			register_user();
			system("pause");
		}
		else if (main_menu_choice == 2) {
			cout << "Login selected." << endl;
			current_user = login();
			system("pause");
		}
		else if (main_menu_choice == 3) {
			make_transaction();
			system("pause");

		}
		else if (main_menu_choice == 4) {
			cout << "Register a pet selected." << endl;
			register_pet();
			system("pause");
		}
		else if (main_menu_choice == 5) {
			cout << "View Blockchain selected." << endl<<endl;
			view_blockchain();
			system("pause");
		}
		else if (main_menu_choice == 6) {
			cout << "View Pets selected" << endl << endl;
			view_pets();
			system("pause");
		}
		else if (main_menu_choice == 7) {
			cout << "Tamper Demo selected" << endl << endl;
			tamper_demo();
			system("pause");
		}
		else if (main_menu_choice == 8) {
			cout << "Exiting the program." << endl;
		}
		else if (main_menu_choice == 9) {
			cout << "Pawlock selected." << endl;
			pawlock_menu();
			system("pause");
		}
		else {
			cout << "Invalid choice. Please try again." << endl;
			system("pause");
		}
	} while (main_menu_choice != 8);
	free_all_memory();
}

int get_time() {
	auto now = chrono::system_clock::now();
	time_t time_now = chrono::system_clock::to_time_t(now);

	tm local_time{};
	if (localtime_s(&local_time, &time_now) != 0) {
		return 1;
	}

	seconds = local_time.tm_sec;
	minute = local_time.tm_min;
	hour = local_time.tm_hour;
	day = local_time.tm_mday;
	month = local_time.tm_mon + 1;
	year = local_time.tm_year + 1900;

	cout << "The current date and time is: " << day << "/" << month << "/" << year << " " << hour << ":" << minute << ":" << seconds << endl;
	return 0;
}

int welcome() {
	initialize_welcome_image();
	display_welcome_image();
	cout << R"(

 ____     ___    __        __   ____   _               _         
|  _ \   / _ \   \ \      / /  / ___| | |__     __ _  (_)  _ __  
| |_) | | |_| |   \ \ /\ / /  | |     | '_ \   / _` | | | | '_ \ 
|  __/  |  _  |    \ V  V /   | |___  | | | | | (_| | | | | | | |
|_|     |_| |_|     \_/\_/     \____| |_| |_|  \__,_| |_| |_| |_|

------------------------------------------------------------------

)";
	if (current_user != -1) {
		cout << "Logged in as: " << users[current_user].owner_name << endl;
		cout << "Account Number: " << users[current_user].account_number << endl;
		cout << "Balance: " << users[current_user].balance << " PAW Coins" << endl;
	}
	return 0;
}
int main_menu() {
	cout << endl << "Welcome to the Blockchain Simulation!" << endl;
	cout << "1. Create Account" << endl;
	cout << "2. Login" << endl;
	cout << "3. Make Transaction" << endl;
	cout << "4. Register a pet" << endl;
	cout << "5. View Blockchain" << endl;
	cout << "6. View Pets" << endl;
	cout << "7. Tamper Demo" << endl;
	cout << "8. Exit" << endl;
	cout << "9. PawLock" << endl;
	cout << "Please select an option: ";
	return read_int();
}
int initialize_blockchain() {

	cout << "Initializing the blockchain..." << endl;

	cout << "\nCreating the Genesis Block..." << endl;
	
	the_block_chain.current_difficulty = 3; //hash must start with 3 zeros
	the_block_chain.mining_reward = 50;
	BLOCK* g = new BLOCK();
	g->block_type = 0;
	g->block_id = 1;
	g->previous_block_id = 0;
	g->index = 0;
	g->next_block = nullptr;
	g->additional_notes = "Genesis Block. Herd & Co. created PawChain out of concern for animal welfare: abandonment, overcrowded shelters, irresponsible ownership and illegal animal trading. Team: Shaheer Ahmad Mirza, Hania Nauman, Rameen Arjmand.";

	get_time();
	g->timestamp = { seconds, minute, hour, day, month, year };
	g->previous_hash = "0";
	g->merkle_root = compute_merkle_root(*g);
	g->hash = paw_hash(block_to_string(*g));

	the_block_chain.head_genesis_block = g;
	the_block_chain.tail_last_block = g;
	the_block_chain.block_count_chain_length = 1;

	cout << "Genesis Block created at: " << g->timestamp.day << "/" << g->timestamp.month << "/"
		<< g->timestamp.year << " " << g->timestamp.hour << ":" << g->timestamp.minute << ":"
		<< g->timestamp.seconds << endl;
	cout << "Genesis Block created with ID: " << g->block_id << endl;
	cout << "Genesis Hash: " << g->hash << endl;



	initialize_accounts();

	cout << "Blockchain initialized." << endl;
	system("pause");
	return 0;
}
bool account_number_exists(unsigned long int number) {
	for (size_t i = 0; i < user_count;i++) {
		if (users[i].account_number == number)
			return true;
	}
	return false;
}
void create_account(string name, int starting_balance) {
	ACCOUNT acc = ACCOUNT();
	do {
		acc.account_number = rand() % 9000 + 1000;
	} while (account_number_exists(acc.account_number));
	acc.owner_name = name;
	acc.balance = starting_balance;
	acc.private_key = rand() % 9000 + 1000;
	acc.public_key = (acc.private_key * 7) % 10007;
	appendd(users, user_count, user_capacity, acc);
	number_of_users++;
	cout << endl << name << "\t| Account No: " << acc.account_number << "\t| Balance: " << acc.balance << " PAW Coins" << endl;
}
int initialize_accounts() {
	cout << "\nInitializing accounts..." << endl;

	srand(static_cast<unsigned int>(time(0)));
	create_account("Shelter Manager", 1000);
	create_account("Veterinarian", 1000);
	create_account("Welfare Officer", 1000);
	cout << "Accounts initialized." << endl << endl;
	users[0].role = "Manager";
	users[1].role = "Vet";
	users[2].role = "Officer";
	users[0].password = paw_hash("manager123");
	users[1].password = paw_hash("vet123");
	users[2].password = paw_hash("officer123");
	return 0;
}
string paw_hash(string data) {
	const unsigned long long seed = 378944654ULL;   // from the roll numbers
	unsigned long long h = 0;

	for (size_t i = 0; i < data.size(); i++) {
		h += static_cast<unsigned char>(data[i]) * (i + 1);   // step 1
		h ^= seed;                                            // step 2
		h *= 31;                                              // step 3
		h ^= (h >> 13);                  // spread bits downward
		h = (h << 7) | (h >> 57);        // rotate left by 7
	}

	// final mixing so every input bit affects every output bit
	// (constants are the MurmurHash3 finalizer, credit it in a comment and your report)
	h ^= (h >> 33);
	h *= 0xff51afd7ed558ccdULL;
	h ^= (h >> 33);
	h *= 0xc4ceb9fe1a85ec53ULL;
	h ^= (h >> 33);

	stringstream ss;
	ss << hex << setw(16) << setfill('0') << h;
	return ss.str();
}
string block_to_string(const BLOCK& b) {
	string s = to_string(b.block_type) + "|" + to_string(b.index) + "|" + to_string(b.block_id) + "|" +
		b.previous_hash + "|" + b.additional_notes + "|" + to_string(b.timestamp.day) +
		"/" + to_string(b.timestamp.month) + "/" + to_string(b.timestamp.year) + " " +
		to_string(b.timestamp.hour) + ":" + to_string(b.timestamp.minute) + ":" +
		to_string(b.timestamp.seconds) + "|" + to_string(b.nonce)+"|D"+to_string(b.difficulty);

	if (b.block_type == 1) {
		const ACCOUNT& a = b.change_in_accounts;
		s += "|A," + to_string(a.account_number) + "," + a.owner_name + "," + a.role + "," +
			to_string(a.public_key) + "," + to_string(a.balance);
	}
	else if (b.block_type == 4 || b.block_type == 32 || b.block_type == 33 ||
		b.block_type == PAWMATCH_REVIEW_BLOCK || b.block_type == PAWLOCK_REPORT_BLOCK ||
		b.block_type == PAWLOCK_UNLOCK_BLOCK) {

		const PET& p = b.change_in_pets;

		s += "|P," + to_string(p.pet_id) + "," +
			p.name + "," + p.species + "," +
			to_string(p.owner_account) + "," +
			to_string(p.flagged) + "," +
			to_string(p.activity_level) + "," +
			to_string(p.living_requirement) + "," +
			to_string(p.care_requirement) + "," +
			to_string(p.experience_requirement) + "," +
			to_string(p.medical_requirement) + "," +
			p.additional_notes;

		if (b.block_type == PAWLOCK_REPORT_BLOCK ||
			b.block_type == PAWLOCK_UNLOCK_BLOCK) {

			s += "|Actor," +
				to_string(b.change_in_accounts.account_number) +
				"," + b.change_in_accounts.role;
		}
	}

	for (int i = 0; i < b.transaction_count; i++) {
		const TRANSACTION& t = b.transactions[i];
		s += "|" + to_string(t.transaction_id) + "," + to_string(t.sender_address) + "," +
			to_string(t.receiver_address) + "," + to_string(t.amount) + "," +
			to_string(t.fee) + "," + to_string(t.pet_id) + "," +
			to_string(t.match_score) + "," + to_string(t.approval_count) +","+ profile_to_string(t.adopter_profile);
	}
	s += "|M," + b.merkle_root;
	return s;
}
void add_block(int menu_choice) {
	BLOCK* b = new BLOCK();

	if (menu_choice == 1) {
		b->change_in_accounts = users[user_count - 1];
		b->change_in_accounts.private_key = 0;   // never store on the chain
		b->change_in_accounts.password = "";     // never store on the chain
		b->block_type = 1;
	}
	else if (menu_choice == 4) {
		b->change_in_pets = pets[pet_count - 1];
		b->additional_notes = pets[pet_count - 1].additional_notes;
		b->block_type = 4;
	}
	
	else if (main_menu_choice == 3) {
		b->block_type = 3 * 10;
		if (transaction_type == 4) {
			b->block_type += 4;
			b->change_in_accounts.password = users[current_user].password;
			b->additional_notes = "Password changed for account number " + to_string(users[current_user].account_number) + "\nNew Password:   " + users[current_user].password;
		}
		if (transaction_type == 1) {
			b->block_type += 1;
			b->transactions[0] = *last_transactions; // Store the last transaction in the block
			b->transaction_count = 1;
			b->additional_notes = "Transaction: " + to_string(last_transactions->amount) + " PAW Coins sent from account " +
				to_string(last_transactions->sender_address) + " to account " + to_string(last_transactions->receiver_address) +
				". Fee: " + to_string(last_transactions->fee) + " PAW Coins.";
		}
		if (transaction_type == 2) {
			b->block_type += 2;
			b->change_in_pets = pets[find_pet_index(last_transactions->pet_id)];
			b->transactions[0] = *last_transactions; // Store the last transaction in the block
			b->transaction_count = 1;
			b->additional_notes = "Pet ownership transferred for pet ID " + to_string(last_transactions->pet_id) +
				" from account " + to_string(last_transactions->sender_address) + " to account " +
				to_string(last_transactions->receiver_address) + ". Fee: " + to_string(last_transactions->fee) + " PAW Coins.";
		}
		if (transaction_type == 3) {
			b->block_type += 3;
			b->change_in_pets = *last_pet_info_change;
			b->transaction_count = 0;

			b->additional_notes =
				"Pet details changed for pet ID " +
				to_string(b->change_in_pets.pet_id) +
				" by account " +
				to_string(users[current_user].account_number);
		}
	}
	append_block_to_chain(b);
}
void append_block_to_chain(BLOCK* b) {
	BLOCK* last = the_block_chain.tail_last_block;

	b->index = last->index + 1;
	b->block_id = last->block_id + 1;
	b->previous_block_id = last->block_id;
	b->previous_hash = last->hash;
	b->next_block = nullptr;

	get_time();

	b->timestamp = {
		seconds, minute, hour, day, month, year
	};

	b->merkle_root = compute_merkle_root(*b);

	mine_block(b);

	last->next_block = b;
	the_block_chain.tail_last_block = b;
	the_block_chain.block_count_chain_length++;
}
bool verify_chain() {
	bool valid = true;
	BLOCK* cur = the_block_chain.head_genesis_block;
	BLOCK* prev = nullptr;

	while (cur != nullptr) {
		string recomputed = paw_hash(block_to_string(*cur));
		if (cur->hash != recomputed) {
			cout << "Block " << cur->index << " has been changed!" << endl << endl;
			cout << "CONTENTS CHANGED" << endl;
			cout << "Stored Hash:     " << cur->hash << endl;
			cout << "Recomputed Hash: " << recomputed << endl << endl;
			valid = false;
		}
		if (cur->merkle_root != compute_merkle_root(*cur)) {
			cout << "Block " << cur->index << ": Merkle root does not match its transactions!" << endl << endl;
			valid = false;
		}
		if (!meets_difficulty(cur->hash, cur->difficulty)) {
			cout << "Block " << cur->index << ": proof-of-work condition not met!" << endl;
			valid = false;
		}
		if (prev != nullptr && cur->previous_hash != prev->hash) {
			cout << "Block " << cur->index << " is not linked to block " << prev->index << "!" << endl << endl;
			valid = false;
		}
		if ((cur->block_type == PAWLOCK_REPORT_BLOCK ||
			cur->block_type == PAWLOCK_UNLOCK_BLOCK) &&
			!verify_pawlock_event(*cur)) {

			cout << "Block " << cur->index
				<< ": Invalid PawLock event!" << endl;

			return false;
		}
		if ((cur->block_type == 32 ||
			cur->block_type == PAWMATCH_REVIEW_BLOCK) &&
			!verify_pawmatch_record(*cur)) {

			cout << "Block " << cur->index
				<< ": Invalid PawMatch assessment!" << endl;

			return false;
		}
		prev = cur;
		cur = cur->next_block;
	}

	if (!valid) {
		cout << "Blockchain is invalid!" << endl << endl;
		return false;
	}
	cout << "Blockchain is valid." << endl << endl;
	return true;
}
// walks the list to the block at this position (0 = genesis)
BLOCK* get_block(int index) {
	BLOCK* cur = the_block_chain.head_genesis_block;
	for (int i = 0; i < index && cur != nullptr; i++)
		cur = cur->next_block;
	return cur;
}
void view_blockchain() {
	BLOCK* cur = the_block_chain.head_genesis_block;

	while (cur != nullptr) {
		cout << "\n--- Block " << cur->index << " ---" << endl;
		cout << "Block ID:       " << cur->block_id << endl;
		cout << "Time:           " << cur->timestamp.day << "/" << cur->timestamp.month << "/"
			<< cur->timestamp.year << " " << cur->timestamp.hour << ":"
			<< cur->timestamp.minute << ":" << cur->timestamp.seconds << endl;
		cout << "Previous Hash:  " << cur->previous_hash << endl;
		cout << "Merkle Root:    " << cur->merkle_root << endl;
		cout << "Nonce / Diff: " << cur->nonce << " / " << cur->difficulty << endl;
		cout << "Hash:           " << cur->hash << endl;
		cout << "Notes:          " << cur->additional_notes << endl;
		cout << "Transactions:   " << cur->transaction_count << endl;

		if (cur->block_type == 1) {
			cout << "Account Created: " << cur->change_in_accounts.owner_name
				<< ", Account Number: " << cur->change_in_accounts.account_number
				<< ", Balance: " << cur->change_in_accounts.balance
				<< ", Role: " << cur->change_in_accounts.role
				<< ", Public Key: " << cur->change_in_accounts.public_key << endl;
		}
		else if (cur->block_type == 4) {
			cout << "Pet Registered: " << cur->change_in_pets.name
				<< ", Species: " << cur->change_in_pets.species
				<< ", Activity Level: " << cur->change_in_pets.activity_level << endl;
		}
		else if (cur->block_type == 3 * 10 + 1) {
			cout << "Transaction: " << cur->transactions[0].amount << " PAW Coins sent from account "
				<< cur->transactions[0].sender_address << " to account "
				<< cur->transactions[0].receiver_address << ". Fee: "
				<< cur->transactions[0].fee << " PAW Coins." << endl;
		}
		else if (cur->block_type == 3 * 10 + 2) {
			cout << "Pet ownership transferred for pet ID " << cur->transactions[0].pet_id
				<< " from account " << cur->transactions[0].sender_address
				<< " to account " << cur->transactions[0].receiver_address
				<< ". Fee: " << cur->transactions[0].fee << " PAW Coins." << endl;
		}
		else if (cur->block_type == 3 * 10 + 4) {
			cout << "Password changed for account number "
				<< cur->change_in_accounts.account_number
				<< ". New Password Hash: " << cur->change_in_accounts.password << endl;
		}
		if (cur->block_type == 32 ||
			cur->block_type == PAWMATCH_REVIEW_BLOCK) {

			cout << "PawMatch Score: "
				<< cur->transactions[0].match_score
				<< "/100" << endl;

			cout << "Assessment: "
				<< pawmatch_result(cur->transactions[0].match_score)
				<< endl;
		}
		cur = cur->next_block;
	}
	cout << endl;
	verify_chain();
}
void tamper_demo() {
	cout << "Before tampering: " << endl;
	verify_chain();

	int count = the_block_chain.block_count_chain_length;
	int n;
	do {
		cout << "Select the block you want to tamper with (0 to " << count - 1 << "): ";
		n = read_int();
		if (n < 0 || n >= count)
			cout << "Invalid block number. Please try again." << endl;
	} while (n < 0 || n >= count);

	BLOCK* target = get_block(n);
	string original_notes = target->additional_notes;
	TIMEE original_timestamp = target->timestamp;

	cout << "Tampering with block " << n << "..." << endl;
	cout << "What would you like to change in this block?" << endl;
	cout << "1. Additional Notes" << endl;
	cout << "2. Timestamp" << endl;
	int to_change = read_int();
	while (to_change < 1 || to_change > 2) {
		cout << "Invalid choice. Enter 1 or 2: ";
		to_change = read_int();
	}

	if (to_change == 1) {
		cout << "ORIGINAL Additional Notes: " << target->additional_notes << endl << endl;
		cout << "Enter new Additional Notes: ";
		getline(cin >> ws, target->additional_notes);
	}
	else {
		cout << "ORIGINAL Timestamp: " << target->timestamp.day << "/" << target->timestamp.month << "/"
			<< target->timestamp.year << " " << target->timestamp.hour << ":"
			<< target->timestamp.minute << ":" << target->timestamp.seconds << endl << endl;
		cout << "Enter new Timestamp" << endl;
		cout << "Day: ";     target->timestamp.day = read_int();
		cout << "Month: ";   target->timestamp.month = read_int();
		cout << "Year: ";    target->timestamp.year = read_int();
		cout << "Hour: ";    target->timestamp.hour = read_int();
		cout << "Minute: ";  target->timestamp.minute = read_int();
		cout << "Seconds: "; target->timestamp.seconds = read_int();
	}

	cout << "\nAfter changing block " << n << ": " << endl;
	verify_chain();

	cout << "Would you like to undo the tampering and restore the original block? (y/n): ";
	char choice;
	cin >> choice;
	if (choice == 'y' || choice == 'Y') {
		target->additional_notes = original_notes;
		target->timestamp = original_timestamp;
		cout << "\nChange undone:" << endl;
		verify_chain();
	}
}
int read_int() {
	int x;
	while (!(cin >> x)) {
		cin.clear();
		cin.ignore(1000, '\n');
		cout << "Please enter a number: ";
	}
	return x;
}
void register_user() {
	string name, pass;
	cout << "Enter your name: ";
	getline(cin >> ws, name);
	cout << "Enter a password: ";
	cin >> pass;

	create_account(name, 100);   // prints the new account number
	users[user_count - 1].role = "User";
	users[user_count - 1].password = paw_hash(pass);

	add_block(1);                // now the block has the role
	cout << "Account created. Remember your account number!" << endl;
}
int login() {
	cout << "Account number: ";
	unsigned long int acc_no = read_int();
	string pass;
	cout << "Password: ";
	cin >> pass;

	for (size_t i = 0; i < user_count; i++) {
		if (users[i].account_number == acc_no && users[i].password == paw_hash(pass) && !pass.empty()) {
			cout << "Welcome, " << users[i].owner_name << " (" << users[i].role << ")" << endl;
			return i;
		}
	}
	cout << "Wrong account number or password." << endl;
	return -1;
}
void register_pet() {

	cout << R"(		
					
		  __      _
		o'')}____//
		 `_/      )
		 (_(_/-(_/

)";

	if (current_user == -1) {
		cout << "Please log in first." << endl;
		return;
	}
	if (users[current_user].role != "Manager") {
		cout << "Only the shelter manager can register pets." << endl;
		return;
	}
	PET p = PET();
	p.pet_id = pet_count + 1;

	cout << "Pet name: ";
	getline(cin >> ws, p.name);
	cout << "Species: ";
	getline(cin >> ws, p.species);
	cout << "Additional notes (optional): ";
	getline(cin >> ws, p.additional_notes);

	cout << "Activity level (1 low, 2 moderate, 3 high): ";
	p.activity_level = read_int();
	while (p.activity_level < 1 || p.activity_level > 3) {
		cout << "Enter 1, 2 or 3: ";
		p.activity_level = read_int();
	}
	cout << "\nPet Requirements (1 = Low, 2 = Moderate, 3 = High)\n";
	p.living_requirement = read_match_level("Living space requirement: ");
	p.care_requirement = read_match_level("Care availability requirement: ");
	p.experience_requirement = read_match_level("Experience requirement: ");
	p.medical_requirement = read_match_level("Medical care requirement: ");
	p.owner_account = users[current_user].account_number; // shelter owns it
	p.flagged = false;

	appendd(pets, pet_count, pet_capacity, p);
	cout << "Pet registered with ID " << p.pet_id << endl;
	add_block(4);
}
void view_pets() {
	if (pet_count == 0) {
		cout << "No pets registered yet." << endl;
		return;
	}
	for (size_t i = 0; i < pet_count; i++) {
		cout << "ID " << pets[i].pet_id << " | " << pets[i].name << " | " << pets[i].species
			<< " | Owner: " << pets[i].owner_account
			<< " | " << (pets[i].flagged ? "FLAGGED" : "OK") << endl;
	}
}
int make_transaction() {

	if (current_user == -1) {
		cout << "Please log in first." << endl;
		return 1;
	}
	cout << "What type of transaction would you like to make?" << endl;
	cout << "1. Send PAW Coins to another user" << endl;
	cout << "2. Transfer ownership of a pet" << endl;
	cout << "3. Change pet details (only for admin)" << endl;
	cout << "4. Change Password" << endl;
	cout << "Enter your choice (1 - 4): ";
	cin >> transaction_type;

	if (transaction_type < 1 || transaction_type > 4) {
		cout << "Invalid choice. Transaction cancelled." << endl;
		return 1;
	}
	if (transaction_type == 4) {
		string new_password;
		cout << "Enter your new password: ";
		cin >> new_password;
		users[current_user].password = paw_hash(new_password);
		cout << "Password changed successfully." << endl;


		add_block(main_menu_choice); // Add the password change to the blockchain

		return 0;
	}

	if (transaction_type == 1) {
		unsigned long int receiver_account;
		float amount = 0.0, fee = 0.0;
		cout << "Enter receiver's account number: ";
		cin >> receiver_account;
		cout << "Enter amount to send: ";
		cin >> amount;
		if (amount <= 0 || fee < 0) {
			cout << "Amount must be positive." << endl;
			return 1;
		}
		fee = 0.01 * amount; // 1% fee
		if (users[current_user].balance < amount + fee) {
			cout << "Insufficient balance for this transaction." << endl;
			return 1;
		}
		bool receiver_found = false;
		for (int i = 0; i < user_count; i++) {
			if (users[i].account_number == receiver_account) {
				users[i].balance += amount; // Add to receiver's balance
				users[current_user].balance -= (amount + fee); // Deduct from sender's balance
				receiver_found = true;

				// Update the last transaction
				unsigned long int next_id = last_transactions->transaction_id + 1;
				*last_transactions = TRANSACTION{};
				last_transactions->transaction_id = next_id;
				last_transactions->receiver_address = receiver_account;
				last_transactions->amount = amount;
				last_transactions->fee = fee;
				last_transactions->sender_address = users[current_user].account_number;
				add_block(main_menu_choice); // Add the transaction to the blockchain
				cout << "Transaction successful. Sent " << amount << " PAW Coins to account " << receiver_account << ". Fee: " << fee << " PAW Coins." << endl;
				break;
			}
		}
		if (!receiver_found) {
			cout << "Receiver account not found." << endl;
			return 1;
		}


		/*

		TRANSACTION trans = TRANSACTION();
		trans.transaction_id = transaction_count + 1;
		cout << "Enter receiver's account number: ";
		trans.receiver_address = read_int();
		cout << "Enter amount to send: ";
		trans.amount = read_int();
		cout << "Enter transaction fee: ";
		trans.fee = read_int();
		cout << "Enter pet ID (if applicable, else enter 0): ";
		trans.pet_id = read_int();
		trans.sender_address = users[current_user].account_number;
		trans.match_score = 0; // Placeholder for match score calculation
		trans.approval_count = 0; // Placeholder for approval count
		appendd(transactions, transaction_count, transaction_capacity, trans);
		transaction_count++;
		cout << "Transaction created with ID: " << trans.transaction_id << endl;
		add_block(main_menu_choice); // Add the transaction to the blockchain
		*/
		return 0;
	}

	if (transaction_type == 2) {
		int pet_id, pet_index, new_owner_index;
		unsigned long int new_owner_account;
		cout << "Enter the pet ID to transfer ownership: ";
		cin >> pet_id;
		cout << "Enter the new owner's account number: ";
		cin >> new_owner_account;
		bool pet_found = false, owner_found = false;
		for (int i = 0; i < pet_count; i++) {
			if (pets[i].pet_id == pet_id) {
				pet_found = true;
				pet_index = i;
				if (pets[i].owner_account != users[current_user].account_number) {
					cout << "You do not own this pet. Transfer denied." << endl;
					return 1;
				}

			}
		}
		if (!pet_found) {
			cout << "Pet ID not found." << endl;
			return 1;
		}
		else if (pet_found) {
			for (int i = 0; i < user_count; i++) {
				if (users[i].account_number == new_owner_account) {
					owner_found = true;
					new_owner_index = i;
					break;
				}
			}
			if (!owner_found) {
				cout << "New owner's account number not found. Transfer denied." << endl;
				return 1;
			}
		}
		if (pet_found && owner_found) {

			if (!can_transfer_pet(pet_id)) {
				cout << "This pet is PawLocked. Transfer denied." << endl;
				return 1;
			}

			if (new_owner_account == users[current_user].account_number) {
				cout << "Cannot transfer a pet to yourself." << endl;
				return 1;
			}

			MATCH_PROFILE profile = read_adopter_profile();

			int score = calculate_pawmatch(pets[pet_index], profile);

			if (score < 0) {
				cout << "Invalid PawMatch profile." << endl;
				return 1;
			}

			cout << "PawMatch: " << score << "/100 - "
				<< pawmatch_result(score) << endl;

			unsigned long int next_id =
				last_transactions->transaction_id + 1;

			*last_transactions = TRANSACTION{};

			last_transactions->transaction_id = next_id;
			last_transactions->sender_address =
				users[current_user].account_number;
			last_transactions->receiver_address = new_owner_account;
			last_transactions->pet_id = pet_id;
			last_transactions->match_score = score;
			last_transactions->adopter_profile = profile;

			get_time();

			last_transactions->timestamp = {
				seconds, minute, hour, day, month, year
			};

			if (score < 65) {
				BLOCK* b = new BLOCK();

				b->block_type = PAWMATCH_REVIEW_BLOCK;
				b->change_in_pets = pets[pet_index];
				b->transactions[0] = *last_transactions;
				b->transaction_count = 1;

				b->additional_notes =
					"Adoption assessment requires review. No transfer.";

				append_block_to_chain(b);

				cout << "Adoption recorded for additional review." << endl;
				cout << "Ownership remains unchanged." << endl;

				return 0;
			}
			pets[pet_index].owner_account = new_owner_account;

			add_block(3);

			cout << "Ownership transferred to account "
				<< new_owner_account << "." << endl;
		}
		if (!pet_found) {
			cout << "Pet ID not found." << endl;
			return 1;
		}
		return 0;
	}

	if (transaction_type == 3) {
		if ((users[current_user].role != "Officer") && (users[current_user].role != "Manager") && (users[current_user].role != "Vet")) {
			cout << "Only admin can change pet details." << endl;
			return 1;
		}


		cout << "Enter the pet ID to change details: ";
		int pet_id, pet_index;
		cin >> pet_id;


		bool pet_found = false;
		for (int i = 0; i < pet_count; i++) {
			if (pets[i].pet_id == pet_id) {
				pet_found = true;
				pet_index = i;
			}
		}
		if (!pet_found) {
			cout << "Pet ID not found." << endl;
			return 1;
		}
		else if (pet_found) {
			cout << "Current details of pet ID " << pets[pet_index].pet_id << ":" << endl;
			cout << "Name: " << pets[pet_index].name << endl;
			cout << "Species: " << pets[pet_index].species << endl;
			cout << "Activity Level: " << pets[pet_index].activity_level << endl;
			cout << "Additional Notes: " << pets[pet_index].additional_notes << endl;
			cout << "Flagged: " << (pets[pet_index].flagged ? "Yes" : "No") << endl << endl;
			int pet_details_to_change;
			do {
				cout << "Which detail would you like to change?" << endl;
				cout << "1. Name" << endl;
				cout << "2. Species" << endl;
				cout << "3. Activity Level" << endl;
				cout << "4. Additional Notes" << endl;
				cout << "0. Exit" << endl;
				cin >> pet_details_to_change;
				if (pet_details_to_change == 1) {
					cout << "Enter new name: ";
					getline(cin >> ws, pets[pet_index].name);
				}
				else if (pet_details_to_change == 2) {
					cout << "Enter new species: ";
					getline(cin >> ws, pets[pet_index].species);
				}
				else if (pet_details_to_change == 3) {
					cout << "Enter new activity level (1 low, 2 moderate, 3 high): ";
					pets[pet_index].activity_level = read_int();
					while (pets[pet_index].activity_level < 1 || pets[pet_index].activity_level > 3) {
						cout << "Enter 1, 2 or 3: ";
						pets[pet_index].activity_level = read_int();
					}
				}
				else if (pet_details_to_change == 4) {
					cout << "Enter new additional notes: ";
					getline(cin >> ws, pets[pet_index].additional_notes);
				}
				else if (pet_details_to_change != 0) {
					cout << "Invalid choice. Please try again." << endl;
				}
			}while(pet_details_to_change != 0);
			*last_pet_info_change = pets[pet_index];
			add_block(main_menu_choice); // Add the pet info change to the blockchain

		}
		return 0;


	}
}

int fullscreen() {


	HWND hwnd = GetConsoleWindow();// Get the handle to the console window

	ShowWindow(hwnd, SW_MAXIMIZE); // Maximize the console window


	keybd_event(VK_MENU, 0, 0, 0);        // Press Alt
	keybd_event(VK_RETURN, 0, 0, 0);      // Press Enter

	keybd_event(VK_RETURN, 0, KEYEVENTF_KEYUP, 0); // Release Enter
	keybd_event(VK_MENU, 0, KEYEVENTF_KEYUP, 0);   // Release Alt

	return 0;

}
int initialize_welcome_image() {
	// Each character is one colored pixel, rendered as a pair of terminal cells.
	// Build the picture as small ASCII pixel art, then translate each symbol to RGB.
	string art[welcome_image_height];
	for (int y = 0; y < welcome_image_height; y++) {
		art[y] = string(welcome_image_width, '.');
	}
	auto paint = [&](int x, int y, char pixel) {
		if (x >= 0 && x < welcome_image_width && y >= 0 && y < welcome_image_height)
			art[y][x] = pixel;
	};
	auto box = [&](int x, int y, int width, int height, char pixel) {
		for (int row = y; row < y + height; row++)
			for (int col = x; col < x + width; col++)
				paint(col, row, pixel);
	};

	// Clouds and a grassy ground frame the little shop.
	box(7, 4, 8, 2, 'c'); box(10, 3, 5, 1, 'c');
	box(49, 5, 9, 2, 'c'); box(52, 4, 5, 1, 'c');
	box(0, 29, welcome_image_width, 6, 'g');
	box(0, 29, welcome_image_width, 1, 'G');

	// Shop roof and warm wooden storefront.
	for (int y = 8; y < 15; y++) {
		int half_width = 2 + (y - 8) * 3;
		for (int x = 35 - half_width; x <= 35 + half_width; x++) paint(x, y, 'r');
	}
	box(16, 14, 38, 15, 'w');
	box(15, 14, 40, 1, 'R');
	box(18, 9, 34, 5, 's');
	const string sign_letters[7][5] = {
		{"###", "#.#", "###", "#..", "#.."}, // P
		{"###", "#..", "##.", "#..", "###"}, // E
		{"###", ".#.", ".#.", ".#.", ".#."}, // T
		{"###", "#..", "###", "..#", "###"}, // S
		{"#.#", "#.#", "###", "#.#", "#.#"}, // H
		{"###", "#.#", "#.#", "#.#", "###"}, // O
		{"###", "#.#", "###", "#..", "#.."}  // P
	};
	for (int letter = 0; letter < 7; letter++)
		for (int row = 0; row < 5; row++)
			for (int col = 0; col < 3; col++)
				if (sign_letters[letter][row][col] == '#')
					paint(20 + letter * 4 + col, 9 + row, 't');
	// Striped awning.
	for (int x = 16; x < 54; x++) {
		char stripe = ((x - 16) / 4) % 2 == 0 ? 'p' : 'y';
		for (int y = 15; y < 18; y++) paint(x, y, stripe);
		paint(x, 18, stripe);
	}
	for (int x = 16; x < 54; x += 4) paint(x, 18, 'W');

	// Display windows, door, and a few potted plants.
	box(19, 20, 11, 7, 'f'); box(20, 21, 9, 5, 'b');
	box(40, 20, 10, 7, 'f'); box(41, 21, 8, 5, 'b');
	box(33, 21, 5, 10, 'd'); box(34, 22, 3, 8, 'D');
	paint(36, 26, 'y');
	box(16, 27, 3, 2, 'o'); box(15, 26, 5, 1, 'g');
	box(51, 27, 3, 2, 'o'); box(50, 26, 5, 1, 'g');

	// A puppy and kitten, drawn large enough to read clearly in the windows.
	box(22, 22, 5, 2, 'h');
	paint(21, 22, 'h'); paint(23, 21, 'h'); paint(24, 21, 'h'); paint(26, 21, 'h'); paint(27, 22, 'h');
	paint(23, 23, 'n'); paint(25, 23, 'n'); paint(24, 24, 'e');
	box(22, 25, 6, 1, 'h'); paint(21, 25, 'h'); paint(28, 25, 'h');
	// Collar and a food bowl on the path by the entrance.
	box(23, 25, 3, 1, 'p');
	box(30, 32, 5, 1, 'B'); paint(31, 31, 'B'); paint(33, 31, 'B');

	// Pointed ears, bright eyes, and whiskers make the second pet a kitten.
	paint(42, 21, 'k'); paint(43, 21, 'k'); paint(47, 21, 'k'); paint(48, 21, 'k');
	box(42, 22, 6, 3, 'k');
	paint(43, 23, 'n'); paint(46, 23, 'n'); paint(44, 24, 'e'); paint(45, 24, 'e');
	paint(41, 24, 'm'); paint(49, 24, 'm');
	box(43, 25, 5, 1, 'k');

	// A friendly shop dog sits on the left side of the storefront.
	box(7, 25, 5, 3, 'h');
	box(8, 22, 4, 3, 'h');
	paint(7, 23, 'h'); paint(8, 21, 'h'); paint(11, 21, 'h'); paint(12, 23, 'h');
	paint(9, 23, 'n'); paint(11, 23, 'n'); paint(10, 24, 'n');
	box(8, 25, 3, 1, 'p');
	paint(12, 25, 'h'); paint(13, 24, 'h');
	paint(8, 28, 'h'); paint(11, 28, 'h');

	// A curious cat sits on the right, with pointed ears and a curled tail.
	box(58, 25, 5, 3, 'a');
	box(59, 22, 5, 4, 'a');
	paint(58, 22, 'a'); paint(59, 21, 'a'); paint(63, 21, 'a'); paint(64, 22, 'a');
	paint(60, 23, 'n'); paint(63, 23, 'n'); paint(61, 24, 'm'); paint(62, 24, 'm');
	paint(58, 24, 'm'); paint(57, 23, 'm'); paint(63, 26, 'm'); paint(64, 25, 'm');
	paint(59, 28, 'a'); paint(62, 28, 'a');

	// Little paw prints on the path.
	for (int x = 25; x <= 43; x += 6) {
		paint(x, 32, 'o'); paint(x - 1, 31, 'o'); paint(x + 1, 31, 'o');
	}

	auto color = [](char pixel, int& r, int& g, int& b) {
		switch (pixel) {
		case 'c': r = 245; g = 252; b = 255; break; // clouds
		case 'g': r = 105; g = 185; b = 105; break; // grass
		case 'G': r = 74; g = 155; b = 82; break;
		case 'r': r = 177; g = 75; b = 67; break; // roof
		case 'R': r = 132; g = 54; b = 54; break;
		case 'w': r = 255; g = 222; b = 164; break; // walls
		case 's': r = 139; g = 82; b = 49; break; // sign
		case 't': r = 255; g = 239; b = 190; break;
		case 'p': r = 244; g = 126; b = 153; break; // awning
		case 'y': r = 255; g = 204; b = 91; break;
		case 'W': r = 255; g = 235; b = 192; break;
		case 'f': r = 119; g = 76; b = 50; break; // window frames
		case 'b': r = 135; g = 211; b = 231; break;
		case 'd': r = 145; g = 91; b = 57; break; // door
		case 'D': r = 177; g = 119; b = 73; break;
		case 'o': r = 183; g = 116; b = 72; break; // pots and paw prints
		case 'h': r = 214; g = 151; b = 88; break; // puppy
		case 'n': r = 75; g = 52; b = 48; break;
		case 'e': r = 255; g = 232; b = 135; break;
		case 'k': r = 238; g = 177; b = 110; break; // kitten
		case 'a': r = 245; g = 245; b = 238; break; // cream pets
		case 'm': r = 124; g = 102; b = 91; break;
		case 'B': r = 92; g = 174; b = 224; break; // water bowl
		default: r = 165; g = 220; b = 238; break; // clear sky
		}
	};
	for (int y = 0; y < welcome_image_height; y++) {
		for (int x = 0; x < welcome_image_width; x++) {
			color(art[y][x], welcome_image[y][x][0], welcome_image[y][x][1], welcome_image[y][x][2]);
		}
	}
	return 0;
}
int display_welcome_image() {
	for (int i = 0; i < welcome_image_height; i++) {
		for (int j = 0; j < welcome_image_width; j++) {

			cout << "\033[48;2;" << welcome_image[i][j][0] << ";" << welcome_image[i][j][1] << ";" << welcome_image[i][j][2] << "m  \033[0m";
		}
		cout << endl;
	}
	return 0;
}
void free_all_memory() {
	BLOCK* cur = the_block_chain.head_genesis_block;
	while (cur != nullptr) {
		BLOCK* next = cur->next_block;
		delete cur;
		cur = next;
	}
	the_block_chain.head_genesis_block = nullptr;
	the_block_chain.tail_last_block = nullptr;
	the_block_chain.block_count_chain_length = 0;

	delete[] users;
	users = nullptr;
	user_count = 0;
	user_capacity = 0;

	delete[] pets;
	pets = nullptr;
	pet_count = 0;
	pet_capacity = 0;
}
// Merkle root: hash each transaction, then hash the results in pairs until one is left.
// Odd rule: if a level has an odd number of hashes, the last one is duplicated.
// A block with no transactions uses the hash of an empty string.
string compute_merkle_root(const BLOCK& b) {
	if (b.transaction_count == 0)
		return paw_hash("");
	string level[10];
	int n = b.transaction_count;
	for (int i = 0; i < n; i++) {
		const TRANSACTION& t = b.transactions[i];

		level[i] = paw_hash(
			to_string(t.transaction_id) + "," + to_string(t.sender_address) + "," +
			to_string(t.receiver_address) + "," + to_string(t.amount) + "," +
			to_string(t.fee) + "," + to_string(t.pet_id) + "," +
			to_string(t.match_score) + "," + profile_to_string(t.adopter_profile)
		);
	}
	while (n > 1) {
		if (n % 2 == 1) {
			level[n] = level[n - 1];
			n++;
		}
		for (int i = 0; i < n / 2; i++)
			level[i] = paw_hash(level[2 * i] + level[2 * i + 1]);
		n = n / 2;
	}
	return level[0];
}
void avalanche_demo() {
	string a = "Pawchain adoption 1";
	string b = "Pawchain adoption 2";
	string ha = paw_hash(a);
	string hb = paw_hash(b);
	int diff = 0;
	for (int i = 0;i < ha.size();i++) {
		int x = stoi(string(1, ha[i]), nullptr, 16) ^ stoi(string(1, hb[i]), nullptr, 16);
		while (x) { diff += x & 1;x >>= 1; }
	}
	cout << a << " -> " << ha << endl;
	cout << b << " -> " << hb << endl;
	cout << diff << " of 64 bits differ (" << diff * 100 / 64 << "%)" << endl;
}
bool meets_difficulty(const string& h, int difficulty) {
	for (int i = 0;i < difficulty;i++)
		if (h[i] != '0') return false;
	return true;
}
void mine_block(BLOCK* b) {
	b->difficulty = the_block_chain.current_difficulty;
	b->nonce = 0;
	unsigned long long attempts = 0;
	auto start = chrono::steady_clock::now();
	while (true) {
		b->hash = paw_hash(block_to_string(*b));
		attempts++;
		if(meets_difficulty(b->hash,b->difficulty)) break;
		b->nonce++;
	}
	auto end = chrono::steady_clock::now();
	double ms = chrono::duration<double, milli>(end - start).count();

	total_attempts += attempts;
	blocks_mined++;
	total_mining_ms += ms;
	cout << "Block mined! Nonce: " << b->nonce << " | Attempts: " << attempts << " | Time: " << ms << " ms" << endl;
}
int find_pet_index(int pet_id) {
	for (int i = 0; i < pet_count; i++) {
		if (pets[i].pet_id == pet_id)
			return i;
	}

	return -1;
}
bool can_transfer_pet(int pet_id) {
	int i = find_pet_index(pet_id);
	return i != -1 && !pets[i].flagged;
}
bool pawlock_reason_valid(const string& reason) {
return reason.find_first_not_of(" \t\r\n")
		!= string::npos;
}
bool pawlock_actor_allowed(const PET& p, const ACCOUNT& actor, bool flag) {
	if (flag) {
		return actor.role == "Manager" ||
			actor.account_number == p.owner_account;
	}

	return actor.role == "Vet" ||
		actor.role == "Officer";
}
bool update_pawlock(int pet_id, bool flag,const string& reason) {

	if (current_user < 0 || current_user >= user_count) {
		cout << "Please log in first." << endl;
		return false;
	}

	int i = find_pet_index(pet_id);

	if (i == -1) {
		cout << "Pet ID not found." << endl;
		return false;
	}

	PET& p = pets[i];
	const ACCOUNT& actor = users[current_user];

	if (!pawlock_actor_allowed(p, actor, flag)) {
		cout << (flag
			? "Only the owner or manager can report this pet."
			: "Only the veterinarian or welfare officer can unlock a pet.")
			<< endl;

		return false;
	}

	if (p.flagged == flag) {
		cout << (flag
			? "Pet is already flagged."
			: "Pet is not flagged.") << endl;

		return false;
	}

	if (!pawlock_reason_valid(reason)) {
		cout << "A reason is required." << endl;
		return false;
	}

	if (!verify_chain()) {
		cout << "Cannot update an invalid blockchain." << endl;
		return false;
	}

	BLOCK* b = new BLOCK();

	b->block_type = flag
		? PAWLOCK_REPORT_BLOCK
		: PAWLOCK_UNLOCK_BLOCK;

	b->change_in_pets = p;
	b->change_in_pets.flagged = flag;
	b->additional_notes = reason;

	b->change_in_accounts.account_number =
		actor.account_number;

	b->change_in_accounts.role = actor.role;

	append_block_to_chain(b);

	p.flagged = flag;

	cout << "Pet " << pet_id
		<< (flag ? " is FLAGGED."
			: " is UNLOCKED.")
		<< endl;

	return true;
}
void pawlock_menu() {
	cout << "\n--- PawLock ---" << endl;

	if (current_user < 0 || current_user >= user_count) {
		cout << "Please log in first." << endl;
		return;
	}

	if (pet_count == 0) {
		cout << "No pets registered." << endl;
		return;
	}

	view_pets();

	cout << "1. Report lost or stolen pet" << endl;
	cout << "2. Unlock after verification" << endl;
	cout << "0. Back" << endl;
	cout << "Choice: ";

	int action = read_int();

	if (action == 0)
		return;

	if (action != 1 && action != 2) {
		cout << "Invalid option." << endl;
		return;
	}

	cout << "Pet ID: ";
	int pet_id = read_int();

	cout << (action == 1
		? "Reason for report: "
		: "Recovery / verification details: ");

	cin.ignore();

	string reason;
	getline(cin, reason);

	update_pawlock(pet_id, action == 1, reason);
}
bool verify_pawlock_event(const BLOCK& b) {
	const PET& after = b.change_in_pets;

	bool flag = b.block_type == PAWLOCK_REPORT_BLOCK;

	const PET* before = nullptr;

	for (const BLOCK* cur =
		the_block_chain.head_genesis_block;
		cur && cur != &b;
		cur = cur->next_block) {
		if ((cur->block_type == 4 ||
			cur->block_type == 32 ||
			cur->block_type == 33 ||
			cur->block_type == PAWLOCK_REPORT_BLOCK ||
			cur->block_type == PAWLOCK_UNLOCK_BLOCK) &&
			cur->change_in_pets.pet_id == after.pet_id) {

			before = &cur->change_in_pets;
		}
	}

	if (!before ||
		!pawlock_reason_valid(b.additional_notes))
		return false;

	if (before->flagged == flag ||
		after.flagged != flag)
		return false;

	if (before->owner_account != after.owner_account ||
		before->name != after.name ||
		before->species != after.species ||
		before->activity_level != after.activity_level ||
		before->living_requirement != after.living_requirement ||
		before->care_requirement != after.care_requirement ||
		before->experience_requirement != after.experience_requirement ||
		before->medical_requirement != after.medical_requirement ||
		before->additional_notes != after.additional_notes)
		return false;

	for (int i = 0; i < user_count; i++) {
		if (users[i].account_number ==
			b.change_in_accounts.account_number) {

			return users[i].role ==
				b.change_in_accounts.role &&
				pawlock_actor_allowed(*before, users[i], flag);
		}
	}

	return false;
}
int read_match_level(const string& prompt) {
	cout << prompt;
	int value = read_int();

	while (value < 1 || value > 3) {
		cout << "Enter 1, 2 or 3: ";
		value = read_int();
	}

	return value;
}
MATCH_PROFILE read_adopter_profile() {
	MATCH_PROFILE adopter;

	cout << "\nAdopter Profile (1 = Low, 2 = Moderate, 3 = High)\n";

	adopter.living = read_match_level("Living space available: ");
	adopter.activity = read_match_level("Activity commitment: ");
	adopter.care = read_match_level("Care availability: ");
	adopter.experience = read_match_level("Pet care experience: ");
	adopter.medical = read_match_level("Medical care availability: ");

	return adopter;
}
int calculate_pawmatch(const PET& p, const MATCH_PROFILE& adopter) {
	int required[5] = {
		p.living_requirement,
		p.activity_level,
		p.care_requirement,
		p.experience_requirement,
		p.medical_requirement
	};

	int available[5] = {
		adopter.living,
		adopter.activity,
		adopter.care,
		adopter.experience,
		adopter.medical
	};

	int weights[5] = { 25, 25, 20, 15, 15 };
	double score = 0;

	for (int i = 0; i < 5; i++) {
		if (required[i] < 1 || required[i] > 3 ||
			available[i] < 1 || available[i] > 3)
			return -1;

		double ratio =
			static_cast<double>(available[i]) / required[i];

		if (ratio > 1.0)
			ratio = 1.0;

		score += weights[i] * ratio;
	}

	return static_cast<int>(score + 0.5);
}
string pawmatch_result(int score) {
	if (score < 0 || score > 100)
		return "Invalid Score";

	if (score >= 85)
		return "Excellent Match";

	if (score >= 65)
		return "Suitable Match";

	return "Additional Review Required";
}
string profile_to_string(const MATCH_PROFILE& p) {
	return to_string(p.living) + "," +
		to_string(p.activity) + "," +
		to_string(p.care) + "," +
		to_string(p.experience) + "," +
		to_string(p.medical);
}
bool verify_pawmatch_record(const BLOCK& b) {
	if (b.transaction_count != 1)
		return false;

	const TRANSACTION& t = b.transactions[0];
	const PET& p = b.change_in_pets;

	int score = calculate_pawmatch(p, t.adopter_profile);

	if (score < 0 ||
		score != t.match_score ||
		t.pet_id != p.pet_id ||
		p.flagged ||
		t.sender_address == t.receiver_address)
		return false;

	if (b.block_type == PAWMATCH_REVIEW_BLOCK)
		return score < 65 &&
		p.owner_account == t.sender_address;

	return score >= 65 &&
		p.owner_account == t.receiver_address;
}