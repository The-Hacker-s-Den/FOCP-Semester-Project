# FOCP-Semester-Project

## Getting the Project:

Make sure Git and a C++ compiler such as MinGW-w64 (with `g++` on your PATH) are installed. In PowerShell, run:

```powershell
git clone https://github.com/The-Hacker-s-Den/FOCP-Semester-Project.git
cd FOCP-Semester-Project
g++ main.cpp -o pawchain.exe
.\pawchain.exe
```
# Test Cases:

## Test 01: Successful pet registration:
Objective: Verify that the shelter manager can register a pet.

Expected result: After the shelter manager enters the pet's details, the program confirms the registration and displays the pet's assigned ID (for example, `Pet registered with ID 1`). The newly registered pet is then available in the pet list.

### Screenshots

![Successful pet registration](<Test Cases/Test 01/Test 01 Successful pet registration.png>)

![Pet registered confirmation](<Test Cases/Test 01/Test 01 Pet registered.png>)


## Test 02: Unauthorized pet registration:

Objective: Verify that a logged-in user without the Manager role cannot register a pet.

Expected result: The program denies the registration and displays `Only the shelter manager can register pets.` No pet is added to the shelter's records.

### Screenshot

![Unauthorized pet registration denied](<Test Cases/Test 02/Test 02 Unauthorized Pet Registration.png>)


## Test 03: Tamper Protection:

Objective: Verify that the program detects unauthorized changes to data stored in a blockchain block.

Expected result: The blockchain is valid before tampering. After changing a block's contents, the program reports that the contents changed, shows a mismatch between the stored and recomputed hashes, and marks the blockchain invalid.

### Screenshot

![Tamper detection showing the blockchain becoming invalid after a block is modified](<Test Cases/Test 03/Test 03 Tamper Detection.png>)

# Member Contributions:


| **Member** | **Contribution** |
| --- | --- |
|Shaheer|Planned the Blockchain structure and also wrote the code for the following functions: `appendd()`, `main_menu()`, `display_pets()`, `register_pet()`, `welcome()`, `initialize_blockchain()`, `add_block()`, `display_welcome_image()`, `avalanche_demo()`, `meets_difficulty()`, `tamper_block()`, ` make_transaction()`, `mine_block()`|
|Rameen Arjmand|Got the idea of PawChain and wrote the code for the following functions: `register_user()`, `is_chain_valid()`, `display_blockchain()`, `verify_blockchain()`, `free_all_memory()`, `create_account()`, `pawhash()`, `block_to_string()`, `initialize_accounts()`|
|Hania Nauman|Created the function for `Login()`, `register_pet()`, `display_pets()`, `register_user()`, `view_pets()`, `read_int()`, `find_pet_index()`|