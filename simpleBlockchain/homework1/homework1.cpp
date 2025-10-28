// homework1.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <fstream>
#include <cstring>
#include<ctime>
const char* USERS_FILE = "users.dat";
const char* TRANSACTIONS_FILE = "blocks.dat";
const double ADMIN_BALANCE = INT_MAX;
const int COMMAND_SIZE = 32;
const int TIME_LENGTH = 20;

#pragma warning (disable: 4996); 


unsigned computeHash(const unsigned char* memory, int length) {
	unsigned hash = 0xbeaf;

	for (int c = 0; c < length; c++) {
		hash += memory[c];
		hash += hash << 10;
		hash ^= hash >> 6;
	}

	hash += hash << 3;
	hash ^= hash >> 11;
	hash += hash << 15;
	return hash;
}

struct User {
	unsigned id;
	char name[128];
};

struct Transaction {
	unsigned sender;
	unsigned receiver;
	double coins;
	long long time;
};

struct TransactionBlock {
	unsigned id;
	unsigned prevBlockId;
	unsigned prevBlockHash;
	int validTransactions;
	Transaction transactions[16];
};


int ID = 0;
size_t usersSize, usersCapacity;
User* users = nullptr;
double* balances = nullptr;
size_t transactionBlocksSize, transactionBlocksCapacity;
TransactionBlock* transactionBlocks = nullptr;
char command[COMMAND_SIZE] = { '\0' };
bool shouldExit = false;
int nextAvailableId = 0;

void setDefaultId()
{
	std::ofstream file(USERS_FILE, std::ios::binary);
	int id = 0;
	if (!file.is_open())
	{
		std::cout << "Could not open file\n";
	}
	file.write((const char*)&id, sizeof(int));

	file.close();
}

int GetFileSize(std::ifstream& file)
{
	
	int currentPos = file.tellg();
	file.seekg(0, std::ios::end);
	int fileSize = file.tellg();
	file.seekg(currentPos);
	return fileSize;
}
bool isEmptyFile(std::ifstream& file)
{
	if (GetFileSize(file) == 0)
	{
		
		return true;
	}
	return false;
}

int getId()
{
	std::ifstream f(USERS_FILE, std::ios::binary);
	if (!f.is_open()) {
		std::cout << "Could not open file\n";
	}
	int id;
	f.read((char*)&id, sizeof(int));

	return id;
}

void readUsersFromFile()
{
	std::ifstream file(USERS_FILE, std::ios::binary);

	try
	{
		usersCapacity = 4;
		if (!file.is_open()) {
			usersSize = 1;
			usersCapacity += usersSize;
			users = new User[usersCapacity];

			users[0].id = nextAvailableId++;
			strcpy(users[0].name, "Admin");
			file.close();
			return;
		}
		int fileSize = GetFileSize(file);
		usersSize = (size_t)((fileSize - sizeof(int)) / sizeof(User));
		usersCapacity += usersSize;
		users = new User[usersCapacity];
		file.read((char*)&nextAvailableId, sizeof(int));
		file.read((char*)users, sizeof(User) * usersSize);

	}
	catch (...)
	{
		std::cout << "Error while reading file: " << USERS_FILE << std::endl;
	}
	file.close();

}
void readTransactionsFromFile()
{
	std::ifstream file(TRANSACTIONS_FILE, std::ios::binary);
	try
	{
		
		transactionBlocksCapacity = 2;
		if (!file.is_open()) {
			transactionBlocksSize = 1;
			transactionBlocksCapacity += transactionBlocksSize;
			transactionBlocks = new TransactionBlock[transactionBlocksCapacity];
			transactionBlocks[0].prevBlockHash = computeHash(nullptr, 0);
			transactionBlocks[0].id = 0;
			transactionBlocks[0].prevBlockId = transactionBlocks[0].id;
			transactionBlocks[0].validTransactions = 1;
			transactionBlocks[0].transactions[0].coins = ADMIN_BALANCE;
			transactionBlocks[0].transactions[0].receiver = transactionBlocks[0].transactions[0].sender = 0;
			transactionBlocks[0].transactions[0].time = time(0);
			file.close();
			return;
		}
		int fileSize = GetFileSize(file);
		transactionBlocksSize = (size_t)(fileSize / sizeof(TransactionBlock));
		transactionBlocksCapacity += transactionBlocksSize;
		transactionBlocks = new TransactionBlock[transactionBlocksCapacity];

		file.read((char*)transactionBlocks, sizeof(TransactionBlock) * transactionBlocksSize);
	}
	catch (...)
	{
		std::cout << "Error while reading file: " << USERS_FILE << std::endl;
	}
	file.close();

}
int getUserIndex(unsigned id)
{
	int start = 0, end = usersSize, middle;
	while (start < end)
	{
		middle = (start + end) / 2;
		if (users[middle].id == id) return middle;
		else if (users[middle].id > id)
			end = middle;
		else
			start = middle;
	}
	return -1;
}

void calcUsersBalances()
{
	balances = new double[usersCapacity];
	for (size_t i = 0; i < usersSize; i++)
	{
		balances[i] = 0;
	}
	int senderIndex;
	int receiverIndex;
	for (size_t i = 0; i < transactionBlocksSize; i++)
	{
		for (size_t j = 0; j < transactionBlocks[i].validTransactions; j++)
		{
			senderIndex = getUserIndex(transactionBlocks[i].transactions[j].sender);
			receiverIndex = getUserIndex(transactionBlocks[i].transactions[j].receiver);
			if (senderIndex != -1)
			{
				balances[senderIndex] -= transactionBlocks[i].transactions[j].coins;
			}
			if (receiverIndex != -1)
			{
				balances[receiverIndex] += transactionBlocks[i].transactions[j].coins;
			}


		}
	}
	balances[0] = ADMIN_BALANCE;
}
void sendCoinsHelper(int senderIndex, int receiverIndex, double coins)
{
	if (transactionBlocks[transactionBlocksSize - 1].validTransactions == 16)
	{
		if (transactionBlocksSize >= transactionBlocksCapacity)
		{
			transactionBlocksCapacity *= 2;
			TransactionBlock* transactionTemp = new TransactionBlock[transactionBlocksCapacity];
			for (size_t i = 0; i < transactionBlocksSize; i++)
			{
				transactionTemp[i] = transactionBlocks[i];
			}
			delete[]transactionBlocks;
			transactionBlocks = transactionTemp;

		}

		transactionBlocks[transactionBlocksSize].id = transactionBlocksSize;
		transactionBlocks[transactionBlocksSize].prevBlockHash = computeHash((const unsigned char*)nullptr, transactionBlocksSize - 1);
		transactionBlocks[transactionBlocksSize].prevBlockId = transactionBlocks[transactionBlocksSize - 1].id;
		transactionBlocks[transactionBlocksSize].validTransactions = 0;
		transactionBlocksSize++;

	}


	TransactionBlock& block = transactionBlocks[transactionBlocksSize - 1];
	block.transactions[block.validTransactions].coins = coins;
	block.transactions[block.validTransactions].sender = users[senderIndex].id;
	block.transactions[block.validTransactions].receiver = users[receiverIndex].id;
	block.transactions[block.validTransactions].time = time(0);

	block.validTransactions++;

	balances[senderIndex] -= coins;
	balances[receiverIndex] += coins;
	balances[0] = ADMIN_BALANCE;
}
int getUserIndexFromName(char name[])
{
	for (size_t i = 0; i < usersSize; i++)
	{
		if (!strcmp(name, users[i].name))
		{
			return i;
		}
	}
	return -1;
}
void sendCoins()
{
	char senderName[128] = { '\0' };
	char receiverName[128] = { '\0' };
	double coins;
	std::cout << "Sender: ";
	std::cin >> senderName;
	std::cout << "Receiver: ";
	std::cin >> receiverName;
	std::cout << "Coins: ";
	std::cin >> coins;

	int senderIndex = getUserIndexFromName(senderName);
	int receiverIndex = getUserIndexFromName(receiverName);
	if (senderIndex == -1 || receiverIndex == -1)
	{
		std::cout << "At least one of the given names is invalid" << std::endl;
		return;
	}
	sendCoinsHelper(senderIndex, receiverIndex, coins);
}



void createUser()
{
	if (usersSize >= usersCapacity)
	{
		usersCapacity *= 2;
		User* tempUsers = new User[usersCapacity];
		double* tempBalances = new double[usersCapacity];
		for (size_t i = 0; i < usersSize; i++)
		{
			tempUsers[i] = users[i];
			tempBalances[i] = balances[i];
		}
		delete[] users;
		delete[]balances;
		users = tempUsers;
		balances = tempBalances;

	}
	char name[128];
	double amount;
	std::cout << "Name: ";
	std::cin >> name;
	std::cout << "Amount: ";
	std::cin >> amount;
	int checkIndex = getUserIndexFromName(name);
	if (checkIndex != -1)
	{
		std::cout << "Cannot create user with that name, because it already exists. " << std::endl;
		return;
	}

	users[usersSize].id = nextAvailableId++;
	strcpy(users[usersSize].name, name);
	balances[usersSize] = amount * 420.0;
	sendCoinsHelper(0, usersSize, balances[usersSize]);
	balances[0] = ADMIN_BALANCE;
	usersSize++;
}
void removeUser()
{
	char name[128];
	std::cout << "Name: ";
	std::cin >> name;
	int userIndex = getUserIndexFromName(name);
	if (userIndex == -1)
	{
		std::cout << "Cannot remove user with that name, because he doesn't exist" << std::endl;
		return;
	}
	for (size_t i = userIndex + 1; i < usersSize; i++)
	{
		users[i - 1] = users[i];
	}
	usersSize--;
}
void verifyTransactionHelper()
{
	for (size_t i = 1; i < transactionBlocksSize; i++)
	{
		if (transactionBlocks[i].prevBlockHash != computeHash(nullptr, i - 1) || transactionBlocks[i].prevBlockId != i - 1)
		{
			std::cout << "Error" << std::endl;
		}

	}
	std::cout << "All Ok" << std::endl;
}
void convertToString(long long time, char str[TIME_LENGTH])
{
	int counter = 0;
	while (time > 0)
	{
		str[counter] = (time % 10) + '0';
		time /= 10;
		counter++;
	}
	for (size_t i = 0; i < counter / 2; i++)
	{
		char temp = str[i];
		str[i] = str[counter - i - 1];
		str[counter - i - 1] = temp;

	}
	str[counter] = '\0';
}
char* createFileName(const char* mainName)
{
	long long currentTime = time(0);
	char timeStr[TIME_LENGTH];
	convertToString(currentTime, timeStr);
	int timeLen = strnlen_s(timeStr, TIME_LENGTH);
	int nameLen = strlen(mainName);
	char* fileName = new char[timeLen + nameLen + 4 + 1];
	fileName[0] = fileName[timeLen + nameLen] = '\0';
	strcat(fileName, mainName);
	strcat(fileName, timeStr);
	strcat(fileName, ".txt");
	return fileName;
}
void wealthiestUsers()
{
	int n;
	std::cout << "Top: ";
	std::cin >> n;
	if (n < 0)
	{
		std::cout << "Invalid count. Should be in positive." << std::endl;
		return;
	}
	if (n > usersSize - 1)
	{
		std::cout << "Top " << n
			<< "is bigger than the count of users, so it would be reduced to"
			<< usersSize - 1 << "(count of all users)" << std::endl;
		n = usersSize - 1;
	}
	int* topUsers = new int[n];
	bool* used = new bool[usersSize];
	for (size_t i = 0; i < usersSize; i++)
	{
		used[i] = false;
	}
	int best;
	for (size_t t = 0; t < n; t++)
	{
		best = -1;
		for (size_t i = 1; i < usersSize; i++)
		{
			if (!used[i])
			{
				if (best == -1 || (best != -1 && balances[best] < balances[t]))
				{
					best = i;
				}
			}
		}
		topUsers[t] = best;
	}
	char* fileName = nullptr;
	try
	{
		fileName = createFileName("whealthiest-users_");
		std::ofstream file(fileName);
		try
		{
			for (size_t i = 0; i < n; i++)
			{
				std::cout << i + 1 << ". " << users[topUsers[i]].name << " " << balances[topUsers[i]] << std::endl;
				file << i + 1 << ". " << users[topUsers[i]].name << " " << balances[topUsers[i]] << std::endl;
			}
		}
		catch (...)
		{
			std::cout << "Error while printing to file whealthiest users" << std::endl;
		}
		file.close();
	}
	catch (...)
	{
		std::cout << "Error while printing whealthiest users" << std::endl;
	}

	delete[]fileName;
	delete[]topUsers;
	delete[]used;


}
double calcBlockSize(size_t index)
{
	double coins = 0.0;
	for (size_t i = 0; i < transactionBlocks[index].validTransactions; i++)
	{
		if ((index == 0 && i != 0) || index!=0)//skip very first default transaction giving admin user infinity money
		{

			coins += transactionBlocks[index].transactions[i].coins;
		}
	}
	return coins;
}
void biggestBlocks()
{
	int n;
	std::cout << "Top: ";
	std::cin >> n;
	if (n < 0)
	{
		std::cout << "Invalid count.Should be in [1; " << transactionBlocksSize << "]." << std::endl;
		return;
	}
	if (n > transactionBlocksSize)
	{
		std::cout << "Top " << n
			<< "is bigger than the count of transaction blocks, so it would be reduced to"
			<< transactionBlocksSize << "(count of all transaction blocks)" << std::endl;
		n = transactionBlocksSize;
	}
	int* topBlocks = new int[n];
	bool* used = new bool[transactionBlocksSize];
	double* blockSizes = new double[transactionBlocksSize];
	for (size_t i = 0; i < transactionBlocksSize; i++)
	{
		used[i] = false;
		blockSizes[i] = calcBlockSize(i);
	}
	int best;
	for (size_t t = 0; t < n; t++)
	{
		best = -1;
		for (size_t i = 0; i < transactionBlocksSize; i++)
		{
			if (!used[i])
			{
				if (best == -1 || (best != -1 && blockSizes[best] < blockSizes[t]))
				{
					best = i;
				}
			}
		}
		topBlocks[t] = best;
	}
	char* fileName = nullptr;
	try
	{
		fileName = createFileName("biggest-blocks_");
		std::ofstream file(fileName);
		try
		{
			for (size_t i = 0; i < n; i++)
			{
				std::cout << i + 1 << ". " << transactionBlocks[topBlocks[i]].id << " " << blockSizes[topBlocks[i]] << std::endl;
				file << i + 1 << ". " << transactionBlocks[topBlocks[i]].id << " " << blockSizes[topBlocks[i]] << std::endl;
			}
		}
		catch (...)
		{
			std::cout << "Error while printing to file biggest blocks" << std::endl;
		}
		file.close();
	}
	catch (...)
	{
		std::cout << "Error while printing biggest blocks" << std::endl;
	}

	delete[]fileName;
	delete[]topBlocks;
	delete[]used;
	delete[]blockSizes;


}

void WriteUsersToFile()
{

	std::ofstream f(USERS_FILE, std::ios::binary);
	try
	{
		if (!f.is_open()) {
			std::cout << "Could not open file\n";
			return;
		}
		
		for (size_t i = 0; i < usersSize; i++)
		{
			std::cout << users[i].name << std::endl;
		}
		f.write((const char*)&nextAvailableId, sizeof(int));
		f.write((const char*)users, sizeof(User) * usersSize);
		
	}
	catch (...)
	{
		std::cout << "Error while updatind user data file" << std::endl;
	}
	f.close();
}
void WriteTransactionBlocksToFile()
{

	std::ofstream f(TRANSACTIONS_FILE, std::ios::binary );
	try
	{
		if (!f.is_open()) {
			std::cout << "Could not open file\n";
			return;
		}		
		f.write((const char*)transactionBlocks, sizeof(TransactionBlock) * transactionBlocksSize);
		
	}
	catch (...)
	{
		std::cout << "Error while updatind user data file" << std::endl;
	}
	f.close();

}
void WriteUsersToFileAndDeleteMemory()
{
	WriteUsersToFile();
	delete[]users;
	delete[]balances;
}
void WriteTransactionBlocksToFileAndDeleteMemory()
{
	WriteTransactionBlocksToFile();
	delete[]transactionBlocks;

}
void WriteToFiles()
{
	WriteUsersToFile();
	WriteTransactionBlocksToFile();
}
int executeCommand()
{
	//1 - no save; 2 -save user; 3 - save blocks; 4-save both
	try
	{
		for (size_t i = 0; i < COMMAND_SIZE; i++)
		{
			command[i] = '\0';
		}
		std::cin >> command;

		if (!strcmp(command, "create-user"))
		{
			createUser();
			return 2;
		}
		else if (!strcmp(command, "remove-user"))
		{
			removeUser();
			return 2;
		}
		else if (!strcmp(command, "send-coins"))
		{
			sendCoins();
			return 3;
		}
		else if (!strcmp(command, "verify-transactions"))
		{
			verifyTransactionHelper();
			return 1;
		}
		else if (!strcmp(command, "wealthiest-users"))
		{
			wealthiestUsers();
			return 1;
		}
		else if (!strcmp(command, "biggest-blocks"))
		{
			biggestBlocks();
			return 1;
		}
		else if (!strcmp(command, "exit"))
		{
			shouldExit = true;
			return 1;
		}
		else
		{
			std::cout << "Invalid command." << std::endl;
			return 1;
		}

	}
	catch (...)
	{
		std::cout << "Error while executing command" << std::endl;
	}
	return 4;
}
void executeCommands()
{
	while (!shouldExit)
	{
		int exitcode = executeCommand();
		if (exitcode>2)
		{
			WriteTransactionBlocksToFile();
		}
		if (exitcode%2==0)
		{
			WriteUsersToFile();
		}

	}
}
void app()
{
	try
	{
		readUsersFromFile();
		readTransactionsFromFile();
		for (size_t i = 0; i < usersSize; i++)
		{
			std::cout << users[i].id << " " << users[i].name <<std:: endl;
		}
		calcUsersBalances();
		executeCommands();
	}
	catch (...)
	{
		std::cout << "Error during app execution" << std::endl;
	}
	WriteUsersToFileAndDeleteMemory();
	WriteTransactionBlocksToFileAndDeleteMemory();

}
int main()
{
	app();
}

// Run program: Ctrl + F5 or Debug > Start Without Debugging menu
// Debug program: F5 or Debug > Start Debugging menu

// Tips for Getting Started: 
//   1. Use the Solution Explorer window to add/manage files
//   2. Use the Team Explorer window to connect to source control
//   3. Use the Output window to see build output and other messages
//   4. Use the Error List window to view errors
//   5. Go to Project > Add New Item to create new code files, or Project > Add Existing Item to add existing code files to the project
//   6. In the future, to open this project again, go to File > Open > Project and select the .sln file
