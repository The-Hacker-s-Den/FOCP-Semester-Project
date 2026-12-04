#include<iostream>
using namespace std;

struct ACCOUNT {
	unsigned long int address;
	string owner_name;
	int public_key;
	int private_key;
	int balance;
};

struct TIMEE{
	int hour;
	int minute;
	int second;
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
	int nonce;
	int difficulty;
	TRANSACTION transactions[10];
	int transaction_count;
	int transaction_hash[10];
	TIMEE timestamp;
	char hash[64];
	BLOCK* next_block;
};

struct Blockchain {
	BLOCK* head_genesis_block;
	BLOCK* tail_last_block;
	int block_count_chain_length;
	int current_difficulty;
	int mining_reward;
};
int main() {
	cout << "Blockchain structure defined successfully!" << endl;
}