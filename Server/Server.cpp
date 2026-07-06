#include <iostream>
#include <winsock2.h>
#include <cstring>
#include <string>
#include <vector>
#include <mutex>
#include <thread>
#include <map>
using namespace std;

// linking needed library
#pragma comment(lib, "ws2_32.lib")

//global variables including locking variable
mutex clientmutex;
vector<SOCKET> clients;
map<SOCKET, string> usernames;



// returns username
static string getUsername(SOCKET CliSocket) {
	string name;
	lock_guard<mutex> lock(clientmutex);
	
	auto is_there = usernames.find(CliSocket);
	if (is_there == usernames.end())
	{
		name = "N/A";
		return name;
	}
	else
	{
		name = is_there->second;
		return name;
	}


}

// disconnects client from server and removes them from vector and map
static void disconnect(SOCKET cliSocket) {
	string leftSender;
	leftSender = getUsername(cliSocket);
	
	lock_guard<mutex> locks(clientmutex);
	for (int i = 0;i < clients.size();i++) {
		if (clients[i] == cliSocket)
		{
			if (leftSender == "N/A") {
				leftSender = to_string(cliSocket);
				clients.erase(clients.begin() + i);
				break;
			}
			usernames.erase(cliSocket);
			clients.erase(clients.begin() + i);
			break;
		}
	}
	cout <<leftSender  << " has left chat" << endl;
	closesocket(cliSocket);

}

// sends message to all other clients except for the sender
static void broadcast(const string &receiveMessage,SOCKET sendersocket) {
	lock_guard<mutex> lock(clientmutex);

	for (size_t i = 0; i < clients.size(); i++)
	{ 
		if (clients[i]==sendersocket)
		{
			continue;
		}
		
		int sent= send(clients[i], receiveMessage.c_str(), receiveMessage.length(), 0);

		if (sent == SOCKET_ERROR) {
		
			cerr <<"failed to send message to: " << to_string(clients[i]) << endl;
		
		}
		
	}


}
//handlesbroadcast and disconnect
static void disconnectHandler(const string &msg, SOCKET clientSocket) {
	broadcast(msg, clientSocket);
	disconnect(clientSocket);

}

// handles receiving messages from the clients, as well as a way to send them to disconnect if needed 
static void handleSocket(SOCKET clientSocket) {
	
	string receiveMessage, completeMessage, senderName;
	const int BUFFER_SIZE = 1024;
	char buffer[BUFFER_SIZE];
	int result;
	bool joinAlert=false;
	size_t delimiter;
	delimiter = string::npos;
	while (true) {

		result = recv(clientSocket, buffer, BUFFER_SIZE, 0);
		if (result > 0) {
			receiveMessage.append(buffer, result);

		}



		while ((delimiter = receiveMessage.find("\n")) != string::npos) {
			
			
			
			completeMessage = receiveMessage.substr(0, delimiter);
			receiveMessage.erase(0, delimiter + 1);

			if (completeMessage == "q") {
				{
					senderName = getUsername(clientSocket);
				}
				if (senderName == "N/A") {
					broadcast(to_string(clientSocket) + " has left chat\n", clientSocket);
				}
				else { 
					broadcast(senderName + " has left chat\n", clientSocket); 
				}

				disconnect(clientSocket);
				return;
			}
			
			{
				senderName = getUsername(clientSocket);
				
				
				if (senderName == "N/A") {
					lock_guard<mutex> lock(clientmutex);
					usernames[clientSocket] = completeMessage;
					joinAlert = true;
				}
				
			}

			if (joinAlert) {
					
					broadcast(completeMessage + " has joined chat\n", clientSocket);
					joinAlert = false;

			}
			else
			{
				string buf = senderName + ": " + completeMessage + "\n";
				broadcast(buf, clientSocket);
			}
			
		}
		
		
		if (result < 0) {
			cerr << "error occurred on recv" << endl;
				
			senderName = getUsername(clientSocket);

			if (senderName == "N/A") {
				disconnectHandler(to_string(clientSocket) + " has left chat\n", clientSocket);
				break;
			
			}
			disconnectHandler(senderName+ " has left chat\n", clientSocket);
			break;

		}
		else if (result == 0) {
			
			senderName = getUsername(clientSocket);
			if (senderName == "N/A") {
				disconnectHandler(to_string(clientSocket) + " has left chat\n", clientSocket);
				break;

			}
			
			disconnectHandler(senderName + " has left chat\n", clientSocket);
			break;

		}
	}
}

//main function to accept clients and create threads for them
int main() {
	int backlogSize = 10;
	int ServerPortAdd = 63321;
	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
		cerr << "socket failed to initialize" << endl;
		return 1;
	}
	SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

	if (serverSocket == INVALID_SOCKET) {

		cerr << "socket failed to initialize" << endl;

		closesocket(serverSocket);
		WSACleanup();
		return 1;
	}


	sockaddr_in serveraddr;
	serveraddr.sin_family = AF_INET;
	serveraddr.sin_port = htons(ServerPortAdd);
	serveraddr.sin_addr.S_un.S_addr = htonl(INADDR_ANY);


	if (bind(serverSocket, (sockaddr*)&serveraddr, sizeof(serveraddr)) != 0) {
		cerr << "failed to bind socket to address" << endl;
		closesocket(serverSocket);
		WSACleanup();
		return 1;

	}
	
	

	if (listen(serverSocket, backlogSize) != 0) {
		cerr << "failed to listen on server socket" << endl;
		closesocket(serverSocket);
		WSACleanup();
		return 1;
	}
	else
	{
		cout << "63321 is listening well" << endl;
	}
	sockaddr_in clientaddr;
	int clientlength = sizeof(clientaddr);
	


	
	
	
	while (true) {
		SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientaddr, &clientlength);
		
		if (clientSocket != INVALID_SOCKET) {
			cout << "A client has connected to the server" << endl;
			
		}
		else
		{
			cerr << "Client did not connect" << endl;
			closesocket(clientSocket);
			closesocket(serverSocket);
			WSACleanup();
			return 1;
		}
		
		{
			lock_guard<mutex> lock(clientmutex);

			clients.push_back(clientSocket);

		}	
		thread clientThread(handleSocket, clientSocket);
		clientThread.detach();
	
	}
	
	
	closesocket(serverSocket);
	WSACleanup();
	return 0;
}
