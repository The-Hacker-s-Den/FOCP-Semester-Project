# FOCP-Semester-Project

## Getting the Project:

To clone the repository and run the setup script in PowerShell, use:

```powershell
git clone https://github.com/The-Hacker-s-Den/FOCP-Semester-Project.git
cd FOCP-Semester-Project
.\pawchain.exe

```

Alternatively, with Git and a C++ compiler such as MinGW-w64 (with `g++` on your PATH) installed, build and run manually in PowerShell:

```powershell
git clone https://github.com/The-Hacker-s-Den/FOCP-Semester-Project.git
cd FOCP-Semester-Project
g++ main.cpp -o pawchain.exe
.\pawchain.exe

```

# Menu Guide:

![PawChain main menu](Screenshots/Menu/Menu.png)

Enter the number of an option at the prompt. Log in before using features that require an account.

| Option | What it does |
| --- | --- |
| 1. Create Account | Registers a new user account. |
| 2. Login | Signs in to an existing account. |
| 3. Make Transaction | Opens options to send PAW Coins, transfer pet ownership, change pet details as an admin, or change your password. Coin transfers and adoption requests enter the mempool. |
| 4. Register a pet | Lets the shelter manager register a pet. |
| 5. View Blockchain | Displays the blockchain. |
| 6. View Pets | Lists registered pets. |
| 7. Tamper Demo | Demonstrates how changes to a block affect chain verification. |
| 8. Exit | Shows the session statistics and closes the program. |
| 9. PawLock | Reports a pet as lost or stolen, or unlocks a pet after verification. |
| 10. View Mempool | Displays pending transactions. |
| 11. Approve Adoption | Lets validators review and approve pending adoption requests. |
| 12. Mine Block | Lets validators mine eligible transactions and verify the chain. |
| 13. Save Blockchain | Saves the current project data. |
| 14. Load Blockchain | Loads previously saved project data. |
| 15. Statistics Report | Displays mining, transaction and wallet statistics. |
| 16. Chain Explorer | Opens block listings, block details, wallet balances and account transaction history. |
| 17. Avalanche Demo | Shows how a small input change affects the PAWHash output. |
| 18. Tamper a Transaction | Demonstrates verification of changes to a transaction. |

The Shelter Manager, Veterinarian and Welfare Officer can approve adoptions and mine blocks.


# Test Cases:

## Test 01: Successful pet registration:
Objective: Verify that the shelter manager can register a pet.

Expected result: After the shelter manager enters the pet's details, the program confirms the registration and displays the pet's assigned ID (for example, `Pet registered with ID 1`). The newly registered pet is then available in the pet list.

### Screenshots

![Successful pet registration](<Screenshots/Test Cases/Test 01/Test 01 Successful pet registration.png>)

![Pet registered confirmation](<Screenshots/Test Cases/Test 01/Test 01 Pet registered.png>)


## Test 02: Unauthorized pet registration:

Objective: Verify that a logged-in user without the Manager role cannot register a pet.

Expected result: The program denies the registration and displays `Only the shelter manager can register pets.` No pet is added to the shelter's records.

### Screenshot

![Unauthorized pet registration denied](<Screenshots/Test Cases/Test 02/Test 02 Unauthorized Pet Registration.png>)


## Test 03: Tamper Protection:

Objective: Verify that the program detects unauthorized changes to data stored in a blockchain block.

Expected result: The blockchain is valid before tampering. After changing a block's contents, the program reports that the contents changed, shows a mismatch between the stored and recomputed hashes, and marks the blockchain invalid.

### Screenshot

![Tamper detection showing the blockchain becoming invalid after a block is modified](<Screenshots/Test Cases/Test 03/Test 03 Tamper Detection.png>)


# Functions used in the project:

The main functions are grouped below by what they do.

### Accounts and pets

| Function | Purpose |
| --- | --- |
| `initialize_accounts()` | Creates the starting accounts and wallets. |
| `register_user()` / `login()` | Registers a user and authenticates an existing account. |
| `register_pet()` | Lets the shelter manager register a pet and record it on the chain. |
| `view_pets()` / `find_pet_index()` | Displays registered pets and locates a pet by ID. |

### Blockchain and verification

| Function | Purpose |
| --- | --- |
| `initialize_blockchain()` | Sets up the blockchain and its genesis block. |
| `add_block()` / `append_block_to_chain()` | Creates or appends blocks for changes in the project. |
| `paw_hash()` / `block_to_string()` | Computes a PAWHash and converts block data to text for hashing. |
| `compute_merkle_root()` | Computes the Merkle root for a block's transactions. |
| `meets_difficulty()` / `mine_block()` | Checks the hash difficulty and searches for a valid nonce. |
| `verify_chain()` / `verify_ledger()` | Checks block integrity and verifies ledger transactions and balances. |
| `sign_transaction()` / `verify_signature()` | Signs transactions and checks their digital signatures. |
| `view_blockchain()` / `chain_explorer_menu()` | Displays blocks, wallet balances and account transaction history. |

### Transactions and adoption

| Function | Purpose |
| --- | --- |
| `make_transaction()` | Opens the transaction workflow. |
| `submit_coin_transaction()` / `submit_adoption_transaction()` | Validates and submits coin transfers or adoption requests. |
| `mempool_add()` / `view_mempool()` / `sort_mempool_by_fee()` | Adds, displays and orders pending transactions. |
| `approve_adoption_menu()` / `count_valid_approvals()` | Collects and checks validator approvals for adoption requests. |
| `mine_menu()` / `mine_coin_batch()` / `mine_adoption()` | Mines transfers or records approved adoptions. |
| `calculate_pawmatch()` / `pawmatch_result()` | Scores a pet's compatibility with an adopter and describes the result. |
| `update_pawlock()` / `can_transfer_pet()` | Updates a pet's flag status and checks whether it can be transferred. |

### Saving and utilities

| Function | Purpose |
| --- | --- |
| `save_all()` / `load_all()` | Saves and restores project data. |
| `statistics_report()` | Displays mining, transaction and wallet statistics. |
| `tamper_demo()` / `tamper_transaction_demo()` | Demonstrates detection of changes to blocks or transactions. |
| `avalanche_menu()` | Demonstrates how small input changes affect PAWHash output. |
| `appendd()` / `read_int()` / `free_all_memory()` | Grows dynamic arrays, reads integer input and releases allocated memory. |


# Member Contributions:


| **Member** | **Contribution** |
| --- | --- |
|Shaheer|Planned the Blockchain structure and also wrote the code for the following functions: `appendd()`, `main_menu()`, `display_pets()`, `register_pet()`, `welcome()`, `initialize_blockchain()`, `add_block()`, `display_welcome_image()`, `avalanche_demo()`, `meets_difficulty()`, `tamper_block()`, ` make_transaction()`, `mine_block()`|
|Rameen Arjmand|Got the idea of PawChain and wrote the code for the following functions: `register_user()`, `is_chain_valid()`, `display_blockchain()`, `verify_blockchain()`, `free_all_memory()`, `create_account()`, `pawhash()`, `block_to_string()`, `initialize_accounts()`|
|Hania Nauman|Created the function for `Login()`, `register_pet()`, `display_pets()`, `register_user()`, `view_pets()`, `read_int()`, `find_pet_index()`, `find_pet_index()`, `calculate_pawmatch()`|
