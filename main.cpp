#include<iostream>
#include<ctime>
#include<vector> // to make array for users
#include<chrono>
using namespace std;

int main_menu();
int welcome();
int initialize_blockchain();
int get_time();
int initialize_accounts();

int hour, minute, seconds, day, month, year;

struct ACCOUNT {
	unsigned long int account_number;
	string owner_name;
	int public_key;
	int private_key;
	int balance;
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
};

struct BLOCK {
	unsigned long int index;
	unsigned long int block_id;
	unsigned long int previous_block_id;
	string additional_notes;
	int nonce;
	int difficulty;
	TRANSACTION transactions[10];
	int transaction_count;
	int transaction_hash[10];
	TIMEE timestamp;
	char hash[64];
	BLOCK* next_block;
};

struct BLOCKCHAIN {
	BLOCK* head_genesis_block;
	BLOCK* tail_last_block;
	int block_count_chain_length;
	int current_difficulty;
	int mining_reward;
};

vector <ACCOUNT> users;
vector <TRANSACTION> transactions;
vector <BLOCK> blocks;

BLOCKCHAIN the_block_chain;

int main() {
	int main_menu_choice;
	system("cls");
	bool first_run = false;
	if (first_run == false) {
		welcome();
		initialize_blockchain();
		first_run = true;
	}
	do {
		system("cls");
		welcome();
		main_menu_choice = main_menu();
		if (main_menu_choice == 1) {
			cout << "Create Account selected." << endl;
		}
		else if (main_menu_choice == 2) {
			cout << "Login selected." << endl;
		}
		else if (main_menu_choice == 3) {
			cout << "Make Transaction selected." << endl;
		}
		else if (main_menu_choice == 4) {
			cout << "Register a pet selected." << endl;
		}
		else if (main_menu_choice == 5) {
			cout << "View Blockchain selected." << endl;
		}
		else if (main_menu_choice == 6) {
			cout << "Exiting the program." << endl;
		}
		else {
			cout << "Invalid choice. Please try again." << endl;
			system("pause");
		}
	} while (main_menu_choice != 6);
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
	cout << R"(

 ____     ___    __        __   ____   _               _         
|  _ \   / _ \   \ \      / /  / ___| | |__     __ _  (_)  _ __  
| |_) | | |_| |   \ \ /\ / /  | |     | '_ \   / _` | | | | '_ \ 
|  __/  |  _  |    \ V  V /   | |___  | | | | | (_| | | | | | | |
|_|     |_| |_|     \_/\_/     \____| |_| |_|  \__,_| |_| |_| |_|

------------------------------------------------------------------

)";
	return 0;
}
int main_menu() {
	cout << "Welcome to the Blockchain Simulation!" << endl;
	cout << "1. Create Account" << endl;
	cout << "2. Login" << endl;
	cout << "3. Make Transaction" << endl;
	cout << "4. Register a pet" << endl;
	cout << "5. View Blockchain" << endl;
	cout << "6. Exit" << endl;
	cout << "Please select an option: ";
	int choice;
	cin >> choice;
	return choice;
}
int initialize_blockchain() {

	cout << "Initializing the blockchain..." << endl;

	cout << "\nCreating the Genesis Block..." << endl;

	blocks.push_back(BLOCK());
	blocks[0].block_id = 1;
	blocks[0].previous_block_id = 0;
	blocks[0].index = 0;
	blocks[0].next_block = nullptr; // to be updated when new blocks are added
	blocks[0].additional_notes = "This is the Genesis Block. This blockchain was created by Herd & Co.";

	get_time();

	blocks[0].timestamp = { seconds, minute, hour, day, month, year }; // Initialize with a default timestamp
	cout << "Genesis Block created at: " << blocks[0].timestamp.day << "/" << blocks[0].timestamp.month << "/" << blocks[0].timestamp.year << " " << blocks[0].timestamp.hour << ":" << blocks[0].timestamp.minute << ":" << blocks[0].timestamp.seconds << endl;

	cout << "Genesis Block created with ID: " << blocks[0].block_id << endl;



	initialize_accounts();

	cout << "Blockchain initialized." << endl;
	system("pause");
	return 0;
}
int initialize_accounts() {
	cout << "\nInitializing accounts..." << endl;

	srand(time(0)); // Seed the random number generator with the current time)

	//Shelter Manager's Account

	users.push_back(ACCOUNT());
	users[0].account_number = rand() % 8999 + 1000;// Generate a random 4-digit account number
	users[0].owner_name = "Shelter Manager";

	// Add code to initialize accounts here
	cout << "Accounts initialized." << endl <<endl;
	return 0;
}

