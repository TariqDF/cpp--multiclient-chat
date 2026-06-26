#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstring>
#include<string>
#include <thread>
using namespace std;

#pragma comment(lib,"ws2_32.lib")
void recievehandle(SOCKET client) {
	string message, reply, newReply;
	size_t delimiter = string::npos;
	int unitsStored;
	char text[1024];
	int textsize = sizeof(text);
	while(true){
		unitsStored = recv(client, text, textsize, 0);
		if (unitsStored > 0) {
			reply.append(text, unitsStored);
		}
		


		while((delimiter=reply.find("\n")) != string::npos) {
			newReply = reply.substr(0, delimiter);
			reply.erase(0, delimiter + 1);
			cout << newReply << endl;
			delimiter = string::npos;
		}
		if (unitsStored < 0) {
			cerr << "error occurred on client recv" << endl;
			return;

		}
		else if (unitsStored == 0) {
			cout << "server disconnected" << endl;
			return;
		
		}
	}



}

int main() {

	WSADATA wsaData;

	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
		cerr << "socket faild to initialize" << endl;
		return 1;
	}

	SOCKET client = socket(AF_INET, SOCK_STREAM, 0);


	if (client == INVALID_SOCKET) {

		cerr << "sockect failed to initialize" << endl;

		closesocket(client);
		WSACleanup();
		return 1;

	}

	sockaddr_in serverAddr;
	serverAddr.sin_family = AF_INET;
	serverAddr.sin_port = htons(63321);



	if (inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr) <= 0) {

		cerr << "address not supported" << endl;
		closesocket(client);
		WSACleanup();
		return 1;
	}

	if (connect(client, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {

		cerr << "failed to connect" << endl;
		closesocket(client);
		WSACleanup();
		return 1;

	}
	else
	{
		cout << "connected sucessfully" << endl;
	}

	
	thread getback(recievehandle, client);
	string message;
	
	cout << "what is your username?: ";
	while (true){
		getline(cin, message);
		if (message == "q") { 
			message += "\n";
			send(client, message.c_str(), message.length(), 0);
			break; 
		}
		message += "\n";
		send(client, message.c_str(), message.length(), 0);
		
	} 
	shutdown(client, SD_BOTH);

	getback.join();

	


	closesocket(client);
	WSACleanup();
	return 0;
}