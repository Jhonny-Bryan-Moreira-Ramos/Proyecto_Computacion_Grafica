#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <vector>


//#include <string.h>
#include <cstring>
#include <sstream>

#include <cstdlib> 
#include <ctime>   

#pragma comment(lib, "ws2_32.lib")

#define PORT 8888
#define BUFFER_SIZE 1024

int main() {
    std::cout << "nuevo server!\n";
    WSADATA wsaData;
    SOCKET serverSocket;
    struct sockaddr_in serverAddr, clientAddr;
    int addrLen = sizeof(clientAddr);
    char buffer[BUFFER_SIZE];
    std::vector<sockaddr_in> clients;

    int numberUser = 2;

    // Inicializar Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed." << std::endl;
        return 1;
    }

    // Crear el socket
    if ((serverSocket = socket(AF_INET, SOCK_DGRAM, 0)) == INVALID_SOCKET) {
        std::cerr << "Socket creation failed." << std::endl;
        WSACleanup();
        return 1;
    }

    // Configurar la dirección del servidor
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(PORT);

    // Enlazar el socket
    if (bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed." << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "Waiting for clients to connect..." << std::endl;

    // Esperar a que se conecten los clientes
    while (clients.size() < numberUser) {
        int recvLen = recvfrom(serverSocket, buffer, BUFFER_SIZE, 0, (struct sockaddr*)&clientAddr, &addrLen);
        if (recvLen == SOCKET_ERROR) {
            std::cerr << "recvfrom failed." << std::endl;
            closesocket(serverSocket);
            WSACleanup();
            return 1;
        }

        // Verificar si el cliente ya está en la lista
        bool isNewClient = true;
        for (const auto& client : clients) {
            if (client.sin_addr.s_addr == clientAddr.sin_addr.s_addr && client.sin_port == clientAddr.sin_port) {
                isNewClient = false;
                break;
            }
        }

        if (isNewClient) {
            clients.push_back(clientAddr);
            std::cout << "Client " << clients.size() << " connected." << std::endl;
        }
    }

    
    // Enviar mensaje de confirmación a los clientes
    int k = 0;
    const char characterArr[3][4] = { "p1", "p2", "p3" };
    for (const auto& client : clients) {
        sendto(serverSocket, characterArr[k], strlen(characterArr[k]), 0, (struct sockaddr*)&client, addrLen);
        k++;
    }

    // Enviar mensaje de confirmación a los clientes
    //p1, p2, p3

    std::cout << "All clients connected. Starting message relay..." << std::endl;


    int idSocket[] = { 0, 0 , 0};

    srand(static_cast<unsigned int>(time(nullptr)));
    int randomNum = rand() % 4;

    // Bucle principal para redirigir mensajes
    while (true) {
        int recvLen = recvfrom(serverSocket, buffer, BUFFER_SIZE, 0, (struct sockaddr*)&clientAddr, &addrLen);
        if (recvLen == SOCKET_ERROR) {
            std::cerr << "recvfrom failed." << std::endl;
            continue;
        }

        buffer[recvLen] = '\0';
        
        std::string stringCube(buffer);
        
        if (stringCube == "end") {
            randomNum = rand() % 4;
            continue;
        }
        
        
        // Usar std::ostringstream en lugar de std::to_string
        std::ostringstream oss;
        oss << randomNum;
        std::string randomNumStr = oss.str();

        std::cout << "el numero random que se ha convertido es: " << randomNumStr << "\n";

        // Construir el nuevo mensaje con ";X"
        std::string modifiedMessage = std::string(buffer) + ";" + randomNumStr;


        std::cout << "buffer recibido y a enviar: " << modifiedMessage << "\n";
        int aux = 0;
        // Redirigir el mensaje a los otros clientes
        for (const auto& client : clients) {
            if (client.sin_addr.s_addr != clientAddr.sin_addr.s_addr || client.sin_port != clientAddr.sin_port) {
                sendto(serverSocket, modifiedMessage.c_str(), modifiedMessage.length(), 0, (struct sockaddr*)&client, addrLen);
                idSocket[aux] = 0;
                aux++;
                continue;
            }
            idSocket[aux]++;
            aux++;
        }

        for (int i = 0; i < numberUser; i++) {
            if (idSocket[i] >= 1000)
            {
                std::cout << "PARECE QUE EL CLIENTE CON ID " << idSocket[i] << " SE HA DESCONECTADO\n";
            }
        }
    }

    // Cerrar el socket y limpiar Winsock
    closesocket(serverSocket);
    WSACleanup();
    return 0;
}