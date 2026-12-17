#include<iostream>
#include<ctime>
#include<vector> // to make array for users
#include<chrono>
#include<string>
#include<cstdlib>
#include<windows.h>
#include<sstream>
#include<iomanip>
using namespace std;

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
void register_pet();
void view_pets();
const int welcome_image_height = 35, welcome_image_width = 70;
int welcome_image[welcome_image_height][welcome_image_width][3];
int initialize_welcome_image();
int display_welcome_image();


bool first_run = true;
unsigned int number_of_users = 0;
int hour, minute, seconds, day, month, year;
int main_menu_choice;

struct ACCOUNT {
	unsigned long int account_number;
	string owner_name;
	int public_key;
	int private_key;
	int balance;
	string role;
	string password;
};

struct TIMEE{
	int seconds;
	int minute;
	int hour;
	int day;
	int month;
	int year;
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
};

struct PET {
	int pet_id;
	string name;
	string species;
	unsigned long int owner_account;
	bool flagged;
	int activity_level;
	string additional_notes;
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

int current_user = -1;   // -1 means nobody is logged in


BLOCKCHAIN the_block_chain;

ACCOUNT* users = nullptr;
int user_count = 0;
int user_capacity = 0;

BLOCK* blocks = nullptr;
int block_count = 0;
int block_capacity = 0;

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








string paw_hash(string data);
string block_to_string(const BLOCK& b);
void add_block(int main_menu_choice);
bool verify_chain();
void view_blockchain();
void tamper_demo();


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
			cout << "Make Transaction selected." << endl;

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
		else {
			cout << "Invalid choice. Please try again." << endl;
			system("pause");
		}
	} while (main_menu_choice != 8);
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
	cout << "Please select an option: ";
	return read_int();
}
int initialize_blockchain() {

	cout << "Initializing the blockchain..." << endl;

	cout << "\nCreating the Genesis Block..." << endl;

	appendd(blocks, block_count, block_capacity, BLOCK());
	blocks[0].block_id = 1;
	blocks[0].previous_block_id = 0;
	blocks[0].index = 0;
	blocks[0].next_block = nullptr; // to be updated when new blocks are added
	blocks[0].additional_notes = "Genesis Block. Herd & Co. created PawChain out of concern for animal welfare: abandonment, overcrowded shelters, irresponsible ownership and illegal animal trading. Team: Shaheer Ahmad Mirza, Hania Nauman, Rameen Arjmand.";

	get_time();

	blocks[0].timestamp = { seconds, minute, hour, day, month, year }; // Initialize with a default timestamp
	blocks[0].previous_hash = "0";
	blocks[0].hash = paw_hash(block_to_string(blocks[0]));

	cout << "Genesis Block created at: " << blocks[0].timestamp.day << "/" << blocks[0].timestamp.month << "/" 
		<< blocks[0].timestamp.year << " " << blocks[0].timestamp.hour << ":" << blocks[0].timestamp.minute << ":" 
		<< blocks[0].timestamp.seconds << endl;
	cout << "Genesis Block created with ID: " << blocks[0].block_id << endl;
	cout << "Genesis Hash: " << blocks[0].hash << endl;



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
	
	if (first_run == false) {

		add_block(main_menu_choice);

	}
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
	const unsigned long long seed = 378944654;
	unsigned long long h = 0;
	for (int i = 0 ; i<data.size();i++) {
		h += static_cast<unsigned char>(data[i]) * (i + 1);
		h ^= seed;
		h *= 31;
	}
	stringstream ss;
	ss << hex << setw(16) << setfill('0') << h;
	return ss.str();
}
string block_to_string(const BLOCK& b) {
	string s = to_string(b.index) + "|" + to_string(b.block_id) + "|" +
		b.previous_hash + "|" + b.additional_notes + "|" + to_string(b.timestamp.day) +
		"/" + to_string(b.timestamp.month) + "/" + to_string(b.timestamp.year) + " " +
		to_string(b.timestamp.hour) + ":" + to_string(b.timestamp.minute) + ":" +
		to_string(b.timestamp.seconds) + "|" + to_string(b.nonce);
	for (int i = 0;i < b.transaction_count;i++) {
		const TRANSACTION& t = b.transactions[i];
		s += "|" + to_string(t.transaction_id) + "," + to_string(t.sender_address) + "," +
			to_string(t.receiver_address) + "," + to_string(t.amount) + "," +
			to_string(t.fee) + "," + to_string(t.pet_id) + "," +
			to_string(t.match_score) + "," + to_string(t.approval_count);
	}
	return s;
}
void add_block(int main_menu_choice) {
	BLOCK b = BLOCK();
	if (main_menu_choice == 1) {

		b.change_in_accounts = users[user_count - 1];
		b.block_type = 1;

	}
	else if (main_menu_choice == 4) {
		b.change_in_pets = pets[pet_count - 1];
		b.additional_notes = pets[pet_count - 1].additional_notes;
		b.block_type = 4;
	}
	b.block_id = block_count + 1;
	b.index = block_count;
	b.block_id = block_count + 1;
	b.previous_block_id = blocks[block_count - 1].block_id;

	/*
	BLOCK b = BLOCK();
	b.index = block_count;
	b.block_id = block_count + 1;
	b.previous_block_id = blocks[block_count - 1].block_id;
	b.previous_hash = blocks[block_count - 1].hash;
	b.transactions[0] = trans;
	b.transaction_count = 1;
	*/
	get_time();
	b.timestamp = { seconds,minute,hour,day,month,year };


	b.previous_hash = blocks[block_count - 1].hash;
	
	b.hash = paw_hash(block_to_string(b));

	appendd(blocks, block_count, block_capacity, b);

	for (size_t i = 0;i + 1 < block_count;i++)
		blocks[i].next_block = &blocks[i + 1];


	the_block_chain.head_genesis_block = &blocks[0];
	the_block_chain.tail_last_block = &blocks[block_count - 1];
	the_block_chain.block_count_chain_length = block_count;


}
bool verify_chain() {
	for (size_t i = 0;i < block_count;i++) {
		if (blocks[i].hash != paw_hash(block_to_string(blocks[i]))) {
			cout << "Block " << i << " has been changed!" << endl<<endl;
			return false;
		}
		if (i > 0 && blocks[i].previous_hash != blocks[i - 1].hash) {
			cout << "Block " << i << " is not linked to block " << i - 1 << "!" << endl<<endl;
			return false;
		}
	}
	cout << "Blockchain is valid." << endl<<endl;
	return true;
}
void view_blockchain() {
	for (int i = 0;i < block_count;i++) {
		if (i == 0) {
			cout << "\n--- Block " << blocks[i].index << " ---" << endl;
			cout << "Block ID:       " << blocks[i].block_id << endl;
			cout << "Time:           " << blocks[i].timestamp.day << "/" << blocks[i].timestamp.month << "/"
				<< blocks[i].timestamp.year << " " << blocks[i].timestamp.hour << ":"
				<< blocks[i].timestamp.minute << ":" << blocks[i].timestamp.seconds << endl;
			cout << "Previous Hash:  " << blocks[i].previous_hash << endl;
			cout << "Hash:           " << blocks[i].hash << endl;
			cout << "Notes:          " << blocks[i].additional_notes << endl;
			cout << "Transactions:   " << blocks[i].transaction_count << endl;
		}
		else if (blocks[i].block_type == 1) {
				cout << "\n--- Block " << blocks[i].index << " ---" << endl;
				cout << "Block ID:       " << blocks[i].block_id << endl;
				cout << "Time:           " << blocks[i].timestamp.day << "/" << blocks[i].timestamp.month << "/"
					<< blocks[i].timestamp.year << " " << blocks[i].timestamp.hour << ":"
					<< blocks[i].timestamp.minute << ":" << blocks[i].timestamp.seconds << endl;
				cout << "Previous Hash:  " << blocks[i].previous_hash << endl;
				cout << "Hash:           " << blocks[i].hash << endl;
				cout << "Notes:          " << blocks[i].additional_notes << endl;
				cout << "Transactions:   " << blocks[i].transaction_count << endl;
				cout << "Account Created: " << blocks[i].change_in_accounts.owner_name
					<< ", Account Number: " << blocks[i].change_in_accounts.account_number
					<< ", Balance: " << blocks[i].change_in_accounts.balance
					<< ", Role: " << blocks[i].change_in_accounts.role
					<< ", Public Key: " << blocks[i].change_in_accounts.public_key
					<< ", Private Key: " << blocks[i].change_in_accounts.private_key
					<< endl;
			}
			else if (blocks[i].block_type == 4) {
				cout << "\n--- Block " << blocks[i].index << " ---" << endl;
				cout << "Block ID:       " << blocks[i].block_id << endl;
				cout << "Time:           " << blocks[i].timestamp.day << "/" << blocks[i].timestamp.month << "/"
					<< blocks[i].timestamp.year << " " << blocks[i].timestamp.hour << ":"
					<< blocks[i].timestamp.minute << ":" << blocks[i].timestamp.seconds << endl;
				cout << "Previous Hash:  " << blocks[i].previous_hash << endl;
				cout << "Hash:           " << blocks[i].hash << endl;
				cout << "Notes:          " << blocks[i].additional_notes << endl;
				cout << "Transactions:   " << blocks[i].transaction_count << endl;
				cout << "Pet Registered: " << blocks[i].change_in_pets.name
					<< ", Species: " << blocks[i].change_in_pets.species
					<< ", Activity Level: " << blocks[i].change_in_pets.activity_level
					<< endl;
			}
	}
	cout << endl;
	verify_chain();
}
void tamper_demo() {
	cout << "Before tampering: " << endl;
	verify_chain();

	string original = blocks[0].additional_notes;
	blocks[0].additional_notes = "hacked";
	cout << "\nAfter changing block 0: " << endl;
	verify_chain();

	blocks[0].additional_notes = original;
	cout << "\nChange undone: " << endl;
	verify_chain();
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

	create_account(name, 100);          // prints the new account number
	users[user_count - 1].role = "User";
	users[user_count - 1].password = paw_hash(pass);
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

	p.owner_account = users[current_user].account_number; // shelter owns it
	p.flagged = false;

	appendd(pets, pet_count, pet_capacity, p);
	cout << "Pet registered with ID " << p.pet_id << endl;
	add_block(main_menu_choice);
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

}
int display_welcome_image() {
	for (int i = 0; i < welcome_image_height; i++) {
		for (int j = 0; j < welcome_image_width; j++) {
			int r = welcome_image[i][j][0];
			int g = welcome_image[i][j][1];
			int b = welcome_image[i][j][2];
			cout << "\033[48;2;" << r << ";" << g << ";" << b << "m  \033[0m";
		}
		cout << endl;
	}

}