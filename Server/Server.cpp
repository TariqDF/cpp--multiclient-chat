#include <iostream>
#include <winsock2.h>
#include <cstring>
#include <string>
#include <vector>
#include <mutex>
#include <thread>
#include <map>
using namespace std;
#pragma comment(lib, "ws2_32.lib")
mutex clientmutex;



vector<SOCKET> clients;
map<SOCKET, string> usernames;
static void disconnect(SOCKET cliSocket) {
	string leftSender;
	lock_guard<mutex> locks(clientmutex);
	for (int i = 0;i < clients.size();i++) {
		if (clients[i] == cliSocket)
		{
			leftSender = usernames[cliSocket];
			usernames.erase(cliSocket);
			clients.erase(clients.begin() + i);
			break;
		}
	}
	cout <<leftSender  << " has left chat" << endl;
	closesocket(cliSocket);

}

static void broadcast(const string &message,SOCKET sendersocket) {
	lock_guard<mutex> lock(clientmutex);

	for (int i = 0; i < clients.size(); i++)
	{ 
		if (clients[i]==sendersocket)
		{
			continue;
		}
		
			send(clients[i], message.c_str(), message.length(), 0);
		
	}


}

static void handleSocket(SOCKET clientSocket) {
	
	string message, newMessage, senderName;
	char buffer[1024];
	int buffersize = sizeof(buffer);
	int result;
	bool joinAlert=false;
	size_t delimiter;
	delimiter = string::npos;
	while (true) {

		result = recv(clientSocket, buffer, buffersize, 0);
		if (result > 0) {
			message.append(buffer, result);

		}



		while ((delimiter = message.find("\n")) != string::npos) {
			
			
			
			newMessage = message.substr(0, delimiter);
			message.erase(0, delimiter + 1);

			if (newMessage == "q") {
				{
					lock_guard<mutex> lock(clientmutex);
					senderName = usernames[clientSocket];
				}
				broadcast(senderName + " has left chat\n", clientSocket);
				disconnect(clientSocket);
				return;
			}
			
			{ lock_guard<mutex> lock(clientmutex);
				auto it = usernames.find(clientSocket);
				
				if (it == usernames.end()) {

					usernames[clientSocket] = newMessage;
					joinAlert = true;
				}
				else { 
					senderName = it->second;
				}
				
			}

			if (joinAlert) {
					
					broadcast(newMessage + " has joined chat\n", clientSocket);
					joinAlert = false;

			}
			else
			{
				string buf = senderName + ": " + newMessage + "\n";
				broadcast(buf, clientSocket);
			}
			
			
			
			
				
		
			
		}
		
		
		if (result < 0) {
			cerr << "error occurred on recv" << endl;
			{
				lock_guard<mutex> lock(clientmutex);
				senderName = usernames[clientSocket];
			}
			broadcast(senderName + " has left chat\n", clientSocket);
			disconnect(clientSocket);
			break;

		}
		else if (result == 0) {
			{
				lock_guard<mutex> lock(clientmutex);
				senderName = usernames[clientSocket];
			}
			broadcast(senderName + " has left chat\n", clientSocket);
			disconnect(clientSocket);
			break;

		}
	}
}


int main() {

	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
		cerr << "socket faild to initialize" << endl;
		return 1;
	}
	SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

	if (serverSocket == INVALID_SOCKET) {

		cerr << "sockect failed to initialize" << endl;

		closesocket(serverSocket);
		WSACleanup();
		return 1;
	}


	sockaddr_in serveraddr;
	serveraddr.sin_family = AF_INET;
	serveraddr.sin_port = htons(63321);
	serveraddr.sin_addr.S_un.S_addr = htonl(INADDR_ANY);


	if (bind(serverSocket, (sockaddr*)&serveraddr, sizeof(serveraddr)) != 0) {
		cerr << "failed to bind socket to address" << endl;
		closesocket(serverSocket);
		WSACleanup();
		return 1;

	}


	if (listen(serverSocket, 10) != 0) {
		cerr << "failed to listen, hard of hearing" << endl;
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
			cout << "bluetooth device has connected succesfully" << endl;
			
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
		thread sendoff(handleSocket, clientSocket);
		sendoff.detach();
	
	}
	
	
	closesocket(serverSocket);
	WSACleanup();
	return 0;
}
