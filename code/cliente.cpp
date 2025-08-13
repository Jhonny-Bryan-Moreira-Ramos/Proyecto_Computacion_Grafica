#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <learnopengl/shader.h>
#include <learnopengl/camera.h>
#include <learnopengl/model.h>

#include <iostream>

#define STB_IMAGE_IMPLEMENTATION 
#include <learnopengl/stb_image.h>

#include <sstream>
#include <cstring>  // Para usar strcpy()

#include <stdio.h>

//librerias para los sockets windows
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")



void parseValues(const std::string& input, std::string& firstElement, float values[6]);
bool createClientSocket(SOCKET& clientSocket, struct sockaddr_in& serverAddr);
bool recvMessage(SOCKET& clientSocket, struct sockaddr_in& serverAddr, char* buffer);


void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 700;

// camera
Camera camera(glm::vec3(0.0f, 3.0f, 3.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

bool cursorEnabled = false;

//variables para rastrear el estado de la pantalla 
bool isFullscreen = false;
int windowedWidth = SCR_WIDTH;
int windowedHeight = SCR_HEIGHT;
int windowedPosX, windowedPosY;

#define SERVER_IP "26.145.122.242"
#define PORT 8888
#define BUFFER_SIZE 1024

//estructura que servirá para poder almacenar las posiciones en que  se mueve el objeto y la posición anterior del mismo, antes de ocurrir una colisión 
struct positionStruct {
    glm::vec3 pos;
    glm::vec3 cameraFront;
    glm::vec3 cameraPos;
    float yaw;
};
typedef struct positionStruct posStruct;
//Función para analizar las colisiones con respecto a los muros del laberinto
bool analyzeCollision(glm::vec3 pos);
bool analyzeCubePos(glm::vec3 pos);


int main()
{
    std::cout << "ESPERANDO CLIENTES...\n";

    SOCKET clientSocket;
    struct sockaddr_in serverAddr;

    if (!createClientSocket(clientSocket, serverAddr)) {
        return 1;
    }


    // Enviar un mensaje inicial para registrar el cliente
    const char* initMsg = "Hello, server!";
    sendto(clientSocket, initMsg, strlen(initMsg), 0, (struct sockaddr*)&serverAddr, sizeof(serverAddr));

    // para esperar que todos los usuarios se conecten antes de iniciar el opengl
    char bufferCharacter[BUFFER_SIZE];
    int lenAux = sizeof(serverAddr);
    int recvLen = recvfrom(clientSocket, bufferCharacter, BUFFER_SIZE, 0, (struct sockaddr*)&serverAddr, &lenAux);
    if (recvLen == SOCKET_ERROR) {
        std::cerr << "recvfrom failed." << std::endl;
        return 1;
    }

    bufferCharacter[recvLen] = '\0';
    std::string stringCharacter(bufferCharacter);
    std::cout << stringCharacter << "\n";

    //waitForClientMessage();
    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation
    // --------------------
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "MAZE BOT", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // tell GLFW to capture our mouse
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // tell stb_image.h to flip loaded texture's on the y-axis (before loading model).
    stbi_set_flip_vertically_on_load(true);

    // configure global opengl state
    // -----------------------------
    glEnable(GL_DEPTH_TEST);

    // build and compile shaders
    // -------------------------
    Shader ourShader("shaders/shader_exercise16_mloading.vs", "shaders/shader_exercise16_mloading.fs");

    // load models

    Model characterModels[] = {
        Model("C:/Users/User/Downloads/mech_drone/mech_drone.obj"),
        Model("C:/Users/User/Downloads/isarts_rpg_2019_project__npc_hooke/robot.obj"),
        Model("C:/Users/User/Downloads/officebot/officebot.obj")
    };

    Model modelBaseHel("C:/Users/User/Downloads/maze/maze.obj");

    Model modelCube("C:/Users/User/Downloads/portal_cube/portal_cube.obj");


    Model lampara("C:/Users/User/Downloads/Lampara3/Lampara3.obj");
    Model lampara2("C:/Users/User/Downloads/Lampara/Lampara.obj");

    Model modelfloor("C:/Users/User/Downloads/checkered_tile_floor/suelo.obj");

    // draw in wireframe
    //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    char buffer[BUFFER_SIZE];

    float coordinates[6] = { 0.0f };

    float val1 = 0, val2 = 0, val3 = 0;
    float angleYawOnline = 0;

    int myCharacter;
    int otherCharacter;

    glm::vec3 mypos;
    glm::vec3 otherpos;

    if (stringCharacter == "p1")
        myCharacter = 0;
    if (stringCharacter == "p2")
        myCharacter = 1;
    if (stringCharacter == "p3")
        myCharacter = 2;


    glm::vec3 translates[] = {
        camera.Position + camera.Front * 2.0f,
        camera.Position + camera.Front * 2.0f,
        camera.Position + camera.Front * 2.0f
    };

    float anglesYaw[] = {
        -camera.Yaw - 80,
        -camera.Yaw - 80,
        -camera.Yaw - 80
    };

    glm::vec3 scalas[] = {
        glm::vec3(8.5f, 8.5f, 8.5f),
        glm::vec3(0.01f, 0.01f, 0.01f),
        glm::vec3(0.9f, 0.9f, 0.9f),
    };



    posStruct modelPosition;
    modelPosition.pos = glm::vec3(0.0f, 0.0f, 0.0f);


    //POSITION CUBE NEW CODE
    float y_cube = 4.0f;
    glm::vec3 positionsCube[]{
        glm::vec3(-61.404f, y_cube, -98.66),
        glm::vec3(-0.565f, y_cube, -96.66),
        glm::vec3(-84.066f, y_cube, 80.865),
        glm::vec3(-108.003f, y_cube, 35.248),
        glm::vec3(-73.616f, y_cube, -51.92),
        glm::vec3(105.504f, y_cube, -36.16),
        glm::vec3(82.01f, y_cube, -96.76),
        glm::vec3(70.242f, y_cube, 106.31),
        glm::vec3(106.313f, y_cube, 34.878)
    };
    //glm::vec3 initialPos = camera.Position + glm::vec3(camera.Front.x, camera.Front.y - 0.5, camera.Front.z) * 2.0f;


    positionStruct initialPos;
    initialPos.pos = camera.Position + glm::vec3(camera.Front.x, camera.Front.y - 0.5, camera.Front.z) * 2.0f;
    initialPos.cameraPos = camera.Position;
    initialPos.cameraFront = camera.Front;
    initialPos.yaw = camera.Yaw;

    float gameStatus = 0.0f;


    // Posiciones de las lámparas con Point Lights
    glm::vec3 pointLightPositions[] = {
        glm::vec3(5.74f, 9.45f, -17.9f),  // Lámpara 1
        glm::vec3(29.22f, 9.45f, -17.9f), // Lámpara 2
        glm::vec3(4.02f, 9.45f, -41.80f), // Lámpara 3
        glm::vec3(39.58f, 9.45f, -41.80f), // Lámpara 4
        glm::vec3(51.75f, 9.45f, -53.80f), // Lámpara 5
        glm::vec3(78.30f, 9.45f, -53.80f), // Lámpara 6
        glm::vec3(66.06f, 9.45f, -29.80f), // Lámpara 7
        glm::vec3(101.76f, 9.45f, -29.80f), // Lámpara 8
        glm::vec3(66.71f, 9.45f, -8.9f), // Lámpara 9
        glm::vec3(94.54f, 9.45f, -8.9f), // Lámpara 10
        glm::vec3(-9.50f, 9.45f, -8.9f), // Lámpara 11
        glm::vec3(-31.12f, 9.45f, -8.9f), // Lámpara 12
        glm::vec3(-57.36f, 9.45f, -8.9f), // Lámpara 13
        glm::vec3(-104.31f, 9.45f, -8.9f), // Lámpara 14
        glm::vec3(-67.57f, 9.45f, -41.80f), // Lámpara 15
        glm::vec3(-67.55f, 9.45f, -20.8f), // Lámpara 16
        glm::vec3(-65.9f, 9.45f, -66.72f), // Lámpara 17
        glm::vec3(-65.9f, 9.45f, 51.09f), // Lámpara 18
        glm::vec3(27.1f, 9.45f, -40.81f), // Lámpara 19
        glm::vec3(27.1f, 9.45f, -78.18f), // Lámpara 20
        glm::vec3(27.1f, 9.45f, -103.76f), // Lámpara 21
        glm::vec3(27.1f, 9.45f, 5.17f), // Lámpara 22
        glm::vec3(27.1f, 9.45f, 99.25f), // Lámpara 23
        glm::vec3(27.1f, 9.45f, 68.39f), // Lámpara 24
        glm::vec3(-53.76f, 9.45f, 64.61f), // Lámpara 25
        glm::vec3(-53.76f, 9.45f, 112.22f), // Lámpara 26
        glm::vec3(-53.76f, 9.45f, 39.92f), // Lámpara 27
        glm::vec3(-53.76f, 9.45f, -4.30f), // Lámpara 28
        glm::vec3(-32.9f, 9.45f, 101.04f), // Lámpara 29
        glm::vec3(-32.9f, 9.45f, 88.03f), // Lámpara 30
        glm::vec3(-32.9f, 9.45f, 53.79f), // Lámpara 31
        glm::vec3(-32.9f, 9.45f, 9.15f), // Lámpara 32
        glm::vec3(-32.9f, 9.45f, -78.20f), // Lámpara 33
        glm::vec3(-89.7f, 9.45f, -91.04f), // Lámpara 34
        glm::vec3(-89.7f, 9.45f, -29.80f), // Lámpara 35
        glm::vec3(-89.7f, 9.45f, 5.02f), // Lámpara 36
        glm::vec3(-89.7f, 9.45f, 58.03f), // Lámpara 37
        glm::vec3(-20.8f, 9.45f, -42.87f), // Lámpara 38
        glm::vec3(-20.8f, 9.45f, -90.87f), // Lámpara 39
        glm::vec3(-20.8f, 9.45f, 42.30f), // Lámpara 40
        glm::vec3(3.2f, 9.45f, -58.72f), // Lámpara 41
        glm::vec3(3.2f, 9.45f, -103.61f), // Lámpara 42
        glm::vec3(3.2f, 9.45f, -5.84f), // Lámpara 43
        glm::vec3(3.2f, 9.45f, 87.82f), // Lámpara 44
        glm::vec3(63.2f, 9.45f, -66.99f), // Lámpara 45
        glm::vec3(63.2f, 9.45f, 4.53f), // Lámpara 46
        glm::vec3(63.2f, 9.45f, 112.46f) // Lámpara 47
    };
    // Configurar luces en OpenGL
    ourShader.use();
    ourShader.setInt("numPointLights", 47);
    for (int i = 0; i < 4; i++) {
        std::string base = "pointLights[" + std::to_string(i) + "]";
        ourShader.setVec3(base + ".position", pointLightPositions[i]);
        ourShader.setVec3(base + ".color", glm::vec3(1.0f, 0.8f, 0.6f)); // Luz cálida
        ourShader.setFloat(base + ".intensity", 1.5f);
    }

    // Configurar Flash Light
    ourShader.setBool("useFlashLight", true);
    ourShader.setVec3("flashLight.position", glm::vec3(-31.51f, 9.7f, 30.06f)); // Posición de la linterna
    ourShader.setVec3("flashLight.direction", glm::normalize(glm::vec3(-0.5f, -0.2f, 0.5f))); // Dirección diagonal hacia abajo
    ourShader.setVec3("flashLight.color", glm::vec3(1.0f, 1.0f, 1.0f)); // Color de la luz
    ourShader.setFloat("flashLight.intensity", 0.3f);
    ourShader.setFloat("flashLight.cutOff", glm::cos(glm::radians(10.0f))); // Ángulo interior
    ourShader.setFloat("flashLight.outerCutOff", glm::cos(glm::radians(12.0f))); // Ángulo exterior


    //RENDER LOOP
    while (!glfwWindowShouldClose(window))
    {
        // per-frame time logic
        // --------------------
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input
        // -----
        processInput(window);

        // render
        // ------
        glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // don't forget to enable shader before setting uniforms
        ourShader.use();



        if (analyzeCubePos(modelPosition.pos)) {
            //modelPosition.pos = initialPos;

            gameStatus = 1.0f;
            modelPosition.pos = initialPos.pos;
            //prevModelPosition.pos = initialPos.pos;
            camera.Position = initialPos.cameraPos;
            camera.Front = initialPos.cameraFront;
            camera.Yaw = initialPos.yaw;
            camera.actualizarCamera(glm::vec3(0.0f, 3.0f, 3.0f));

            sendto(clientSocket, "end\0", strlen("end\0"), 0, (struct sockaddr*)&serverAddr, sizeof(serverAddr));
        }

        // view/projection transformations
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 1000.0f);
        glm::mat4 view = camera.GetViewMatrix();
        ourShader.setMat4("projection", projection);
        ourShader.setMat4("view", view);

        glm::vec3 cameraFrontAux = glm::vec3(camera.Front.x, camera.Front.y - 0.5, camera.Front.z);
        posStruct prevModelPosition = modelPosition;
        modelPosition.pos = camera.Position + cameraFrontAux * 5.0f;
        modelPosition.cameraFront = camera.Front;
        modelPosition.cameraPos = camera.Position;
        modelPosition.yaw = camera.Yaw;


        angleYawOnline = camera.Yaw;
        val1 = modelPosition.pos.x;
        val2 = modelPosition.pos.y;
        val3 = modelPosition.pos.z;


        glm::mat4 base = glm::mat4(1.0f);
        base = glm::translate(base, glm::vec3(0.0f, 0.0f, 0.0f));
        base = glm::scale(base, glm::vec3(6.0f, 6.0f, 6.0f));
        ourShader.setMat4("model", base);
        modelBaseHel.Draw(ourShader);

        glm::mat4 portal_cube = glm::mat4(1.0f);
        portal_cube = glm::translate(portal_cube, positionsCube[(int)coordinates[5]]);
        float cube_angle = glfwGetTime() * 50.0f;
        portal_cube = glm::rotate(portal_cube, glm::radians(cube_angle), glm::vec3(1.0f, 1.0f, 0.0f));
        portal_cube = glm::scale(portal_cube, glm::vec3(0.8f, 0.8f, 0.8f));
        ourShader.setMat4("model", portal_cube);
        modelCube.Draw(ourShader);


        snprintf(buffer, sizeof(buffer), "%s;%f;%f;%f;%f;%f", bufferCharacter, val1, val2, val3, angleYawOnline, gameStatus);
        sendto(clientSocket, buffer, strlen(buffer), 0, (struct sockaddr*)&serverAddr, sizeof(serverAddr));
        gameStatus = 0.0f;
        //std::cout << "||||||||" << buffer << "\n";


        char buffer[BUFFER_SIZE];


        recvMessage(clientSocket, serverAddr, buffer);
        std::cout << "buffer recibido: " << buffer << "\n";
        std::string firstValue;
        parseValues(buffer, firstValue, coordinates);
        std::cout << "primer valor: " << firstValue << "| x: " << coordinates[0] << "| y: " << coordinates[1] << "| z: " << coordinates[2] << "| angel: " << coordinates[3]
            << " | status: " << coordinates[4] << "| index: " << coordinates[5] << "\n";


        if (coordinates[4] >= 0.5f) {

            modelPosition.pos = initialPos.pos;
            prevModelPosition.pos = initialPos.pos;
            camera.Position = initialPos.cameraPos;
            camera.Front = initialPos.cameraFront;
            camera.Yaw = initialPos.yaw;
            //camera(glm::vec3(0.0f, 0.0f, 3.0f));
            camera.actualizarCamera(glm::vec3(0.0f, 3.0f, 3.0f));


            for (int i = 0; i < 2; i++) {
                translates[i] = initialPos.cameraPos;

                glm::mat4 modelAux = glm::mat4(1.0f);
                modelAux = glm::translate(modelAux, translates[i]);
                modelAux = glm::rotate(modelAux, -camera.Yaw - 80, glm::vec3(0.0f, 1.0f, 0.0f));
                modelAux = glm::scale(modelAux, scalas[i]);
                ourShader.setMat4("model", modelAux);
                characterModels[i].Draw(ourShader);

            }
        }
        else {
            if (firstValue == "p1")
                otherCharacter = 0;
            if (firstValue == "p2")
                otherCharacter = 1;
            if (firstValue == "p3")
                otherCharacter = 2;


            for (int i = 0; i < 2; i++) {
                if (i == myCharacter) {

                    if (analyzeCollision(modelPosition.pos)) {
                        modelPosition = prevModelPosition;
                        camera.Front = prevModelPosition.cameraFront;
                        camera.Position = prevModelPosition.cameraPos;
                        camera.Yaw = prevModelPosition.yaw;
                    }
                    float angle = -camera.Yaw - 80;
                    glm::mat4 model = glm::mat4(1.0f);
                    model = glm::translate(model, modelPosition.pos);
                    model = glm::rotate(model, glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
                    model = glm::scale(model, scalas[i]);
                    ourShader.setMat4("model", model);
                    characterModels[i].Draw(ourShader);
                    translates[i] = modelPosition.pos;
                    anglesYaw[i] = angle;
                    std::cout << "position x: " << modelPosition.pos.x << " | y: " << modelPosition.pos.x << " |z" << modelPosition.pos.z << "\n";
                    continue;
                }

                if (i == otherCharacter) {
                    float otherAngle = -coordinates[3] - 80;
                    glm::mat4 model = glm::mat4(1.0f);
                    model = glm::translate(model, glm::vec3(coordinates[0], coordinates[1], coordinates[2]));
                    model = glm::rotate(model, glm::radians(otherAngle), glm::vec3(0.0f, 1.0f, 0.0f));
                    model = glm::scale(model, scalas[i]);
                    ourShader.setMat4("model", model);
                    characterModels[i].Draw(ourShader);
                    translates[i] = glm::vec3(coordinates[0], coordinates[1], coordinates[2]);
                    anglesYaw[i] = otherAngle;
                    continue;
                }

                glm::mat4 model = glm::mat4(1.0f);
                model = glm::translate(model, translates[i]);
                model = glm::rotate(model, glm::radians(anglesYaw[i]), glm::vec3(0.0f, 1.0f, 0.0f));
                model = glm::scale(model, scalas[i]);
                ourShader.setMat4("model", model);
                characterModels[i].Draw(ourShader);
            }

        }



        glm::mat4 floor = glm::mat4(1.0f);
        floor = glm::translate(floor, glm::vec3(0.0f, 0.0f, 0.0f));
        floor = glm::scale(floor, glm::vec3(1.2f, 1.0f, 1.2f));
        ourShader.setMat4("model", floor);
        modelfloor.Draw(ourShader);





        // Renderizar la lámpara
        // Renderizar la lámpara 1 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 1); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[0].position", pointLightPositions[0]);
        ourShader.setVec3("pointLights[0].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[0].intensity", 1.5f);

        glm::mat4 lampModel = glm::mat4(1.0f);
        lampModel = glm::translate(lampModel, glm::vec3(5.74f, 9.45f, -17.9f)); // Posición de la lámpara
        lampModel = glm::scale(lampModel, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 2 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 2); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[1].position", pointLightPositions[1]);
        ourShader.setVec3("pointLights[1].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[1].intensity", 1.5f);

        glm::mat4 lampModel1 = glm::mat4(1.0f);
        lampModel1 = glm::translate(lampModel1, glm::vec3(29.22f, 9.45f, -17.9f)); // Posición de la lámpara
        lampModel1 = glm::scale(lampModel1, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel1);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 3 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 3); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[2].position", pointLightPositions[2]);
        ourShader.setVec3("pointLights[2].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[2].intensity", 1.5f);

        glm::mat4 lampModel2 = glm::mat4(1.0f);
        lampModel2 = glm::translate(lampModel2, glm::vec3(4.02f, 9.45f, -41.80f)); // Posición de la lámpara
        lampModel2 = glm::scale(lampModel2, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel2);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 4 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 4); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[3].position", pointLightPositions[3]);
        ourShader.setVec3("pointLights[3].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[3].intensity", 1.5f);

        glm::mat4 lampModel3 = glm::mat4(1.0f);
        lampModel3 = glm::translate(lampModel3, glm::vec3(39.58f, 9.45f, -41.80f)); // Posición de la lámpara
        lampModel3 = glm::scale(lampModel3, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel3);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 5 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 5); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[4].position", pointLightPositions[4]);
        ourShader.setVec3("pointLights[4].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[4].intensity", 1.5f);

        glm::mat4 lampModel4 = glm::mat4(1.0f);
        lampModel4 = glm::translate(lampModel4, glm::vec3(51.75f, 9.45f, -53.80f)); // Posición de la lámpara
        lampModel4 = glm::scale(lampModel4, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel4);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 6 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 6); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[5].position", pointLightPositions[5]);
        ourShader.setVec3("pointLights[5].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[5].intensity", 1.5f);

        glm::mat4 lampModel5 = glm::mat4(1.0f);
        lampModel5 = glm::translate(lampModel5, glm::vec3(78.30f, 9.45f, -53.80f)); // Posición de la lámpara
        lampModel5 = glm::scale(lampModel5, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel5);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 7 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 7); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[6].position", pointLightPositions[6]);
        ourShader.setVec3("pointLights[6].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[6].intensity", 1.5f);

        glm::mat4 lampModel6 = glm::mat4(1.0f);
        lampModel6 = glm::translate(lampModel6, glm::vec3(66.06f, 9.45f, -29.80f)); // Posición de la lámpara
        lampModel6 = glm::scale(lampModel6, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel6);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 8 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 8); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[7].position", pointLightPositions[7]);
        ourShader.setVec3("pointLights[7].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[7].intensity", 1.5f);

        glm::mat4 lampModel7 = glm::mat4(1.0f);
        lampModel7 = glm::translate(lampModel7, glm::vec3(101.76f, 9.45f, -29.80f)); // Posición de la lámpara
        lampModel7 = glm::scale(lampModel7, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel7);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 9 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 9); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[8].position", pointLightPositions[8]);
        ourShader.setVec3("pointLights[8].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[8].intensity", 1.5f);

        glm::mat4 lampModel8 = glm::mat4(1.0f);
        lampModel8 = glm::translate(lampModel8, glm::vec3(66.71f, 9.45f, -8.9f)); // Posición de la lámpara
        lampModel8 = glm::rotate(lampModel8, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel8 = glm::scale(lampModel8, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel8);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 10 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 10); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[9].position", pointLightPositions[9]);
        ourShader.setVec3("pointLights[9].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[9].intensity", 1.5f);

        glm::mat4 lampModel9 = glm::mat4(1.0f);
        lampModel9 = glm::translate(lampModel9, glm::vec3(94.54f, 9.45f, -8.9f)); // Posición de la lámpara
        lampModel9 = glm::rotate(lampModel9, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel9 = glm::scale(lampModel9, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel9);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 11 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 11); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[10].position", pointLightPositions[10]);
        ourShader.setVec3("pointLights[10].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[10].intensity", 1.5f);

        glm::mat4 lampModel10 = glm::mat4(1.0f);
        lampModel10 = glm::translate(lampModel10, glm::vec3(-9.50f, 9.45f, -8.9f)); // Posición de la lámpara
        lampModel10 = glm::rotate(lampModel10, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel10 = glm::scale(lampModel10, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel10);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 12 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 12); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[11].position", pointLightPositions[11]);
        ourShader.setVec3("pointLights[11].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[11].intensity", 1.5f);

        glm::mat4 lampModel11 = glm::mat4(1.0f);
        lampModel11 = glm::translate(lampModel11, glm::vec3(-31.12f, 9.45f, -8.9f)); // Posición de la lámpara
        lampModel11 = glm::rotate(lampModel11, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel11 = glm::scale(lampModel11, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel11);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 13 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 13); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[12].position", pointLightPositions[12]);
        ourShader.setVec3("pointLights[12].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[12].intensity", 1.5f);

        glm::mat4 lampModel12 = glm::mat4(1.0f);
        lampModel12 = glm::translate(lampModel12, glm::vec3(-57.36f, 9.45f, -8.9f)); // Posición de la lámpara
        lampModel12 = glm::rotate(lampModel12, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel12 = glm::scale(lampModel12, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel12);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 14 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 14); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[13].position", pointLightPositions[13]);
        ourShader.setVec3("pointLights[13].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[13].intensity", 1.5f);

        glm::mat4 lampModel13 = glm::mat4(1.0f);
        lampModel13 = glm::translate(lampModel13, glm::vec3(-104.31f, 9.45f, -8.9f)); // Posición de la lámpara
        lampModel13 = glm::rotate(lampModel13, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel13 = glm::scale(lampModel13, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel13);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 15 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 15); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[14].position", pointLightPositions[14]);
        ourShader.setVec3("pointLights[14].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[14].intensity", 1.5f);

        glm::mat4 lampModel14 = glm::mat4(1.0f);
        lampModel14 = glm::translate(lampModel14, glm::vec3(-67.57f, 9.45f, -41.80f)); // Posición de la lámpara
        lampModel14 = glm::scale(lampModel14, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel14);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 16 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 16); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[15].position", pointLightPositions[15]);
        ourShader.setVec3("pointLights[15].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[15].intensity", 1.5f);

        glm::mat4 lampModel15 = glm::mat4(1.0f);
        lampModel15 = glm::translate(lampModel15, glm::vec3(-67.55f, 9.45f, -20.8f)); // Posición de la lámpara
        lampModel15 = glm::rotate(lampModel15, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel15 = glm::scale(lampModel15, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel15);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 17 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 17); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[16].position", pointLightPositions[16]);
        ourShader.setVec3("pointLights[16].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[16].intensity", 1.5f);

        glm::mat4 lampModel16 = glm::mat4(1.0f);
        lampModel16 = glm::translate(lampModel16, glm::vec3(-65.9f, 9.45f, -66.72f)); // Posición de la lámpara
        lampModel16 = glm::rotate(lampModel16, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel16 = glm::scale(lampModel16, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel16);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 18 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 18); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[17].position", pointLightPositions[17]);
        ourShader.setVec3("pointLights[17].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[17].intensity", 1.5f);

        glm::mat4 lampModel17 = glm::mat4(1.0f);
        lampModel17 = glm::translate(lampModel17, glm::vec3(-65.9f, 9.45f, 51.09f)); // Posición de la lámpara
        lampModel17 = glm::rotate(lampModel17, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel17 = glm::scale(lampModel17, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel17);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 19 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 19); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[18].position", pointLightPositions[18]);
        ourShader.setVec3("pointLights[18].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[18].intensity", 1.5f);

        glm::mat4 lampModel18 = glm::mat4(1.0f);
        lampModel18 = glm::translate(lampModel18, glm::vec3(27.1f, 9.45f, -40.81f)); // Posición de la lámpara
        lampModel18 = glm::rotate(lampModel18, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel18 = glm::scale(lampModel18, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel18);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 20 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 20); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[19].position", pointLightPositions[19]);
        ourShader.setVec3("pointLights[19].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[19].intensity", 1.5f);

        glm::mat4 lampModel19 = glm::mat4(1.0f);
        lampModel19 = glm::translate(lampModel19, glm::vec3(27.1f, 9.45f, -78.18f)); // Posición de la lámpara
        lampModel19 = glm::rotate(lampModel19, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel19 = glm::scale(lampModel19, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel19);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 21 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 21); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[20].position", pointLightPositions[20]);
        ourShader.setVec3("pointLights[20].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[20].intensity", 1.5f);

        glm::mat4 lampModel20 = glm::mat4(1.0f);
        lampModel20 = glm::translate(lampModel20, glm::vec3(27.1f, 9.45f, -103.76f)); // Posición de la lámpara
        lampModel20 = glm::rotate(lampModel20, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel20 = glm::scale(lampModel20, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel20);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 22 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 22); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[21].position", pointLightPositions[21]);
        ourShader.setVec3("pointLights[21].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[21].intensity", 1.5f);

        glm::mat4 lampModel21 = glm::mat4(1.0f);
        lampModel21 = glm::translate(lampModel21, glm::vec3(27.1f, 9.45f, 5.17f)); // Posición de la lámpara
        lampModel21 = glm::rotate(lampModel21, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel21 = glm::scale(lampModel21, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel21);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 23 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 23); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[22].position", pointLightPositions[22]);
        ourShader.setVec3("pointLights[22].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[22].intensity", 1.5f);

        glm::mat4 lampModel22 = glm::mat4(1.0f);
        lampModel22 = glm::translate(lampModel22, glm::vec3(27.1f, 9.45f, 99.25f)); // Posición de la lámpara
        lampModel22 = glm::rotate(lampModel22, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel22 = glm::scale(lampModel22, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel22);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 24 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 24); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[23].position", pointLightPositions[23]);
        ourShader.setVec3("pointLights[23].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[23].intensity", 1.5f);

        glm::mat4 lampModel23 = glm::mat4(1.0f);
        lampModel23 = glm::translate(lampModel23, glm::vec3(27.1f, 9.45f, 68.39f)); // Posición de la lámpara
        lampModel23 = glm::rotate(lampModel23, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel23 = glm::scale(lampModel23, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel23);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 25 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 25); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[24].position", pointLightPositions[24]);
        ourShader.setVec3("pointLights[24].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[24].intensity", 1.5f);

        glm::mat4 lampModel24 = glm::mat4(1.0f);
        lampModel24 = glm::translate(lampModel24, glm::vec3(-53.76f, 9.45f, 64.61f)); // Posición de la lámpara
        lampModel24 = glm::rotate(lampModel24, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel24 = glm::scale(lampModel24, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel24);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 26 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 26); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[25].position", pointLightPositions[25]);
        ourShader.setVec3("pointLights[25].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[25].intensity", 1.5f);

        glm::mat4 lampModel25 = glm::mat4(1.0f);
        lampModel25 = glm::translate(lampModel25, glm::vec3(-53.76f, 9.45f, 112.22f)); // Posición de la lámpara
        lampModel25 = glm::rotate(lampModel25, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel25 = glm::scale(lampModel25, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel25);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 27 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 27); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[26].position", pointLightPositions[26]);
        ourShader.setVec3("pointLights[26].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[26].intensity", 1.5f);

        glm::mat4 lampModel26 = glm::mat4(1.0f);
        lampModel26 = glm::translate(lampModel26, glm::vec3(-53.76f, 9.45f, 39.92f)); // Posición de la lámpara
        lampModel26 = glm::rotate(lampModel26, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel26 = glm::scale(lampModel26, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel26);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 28 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 28); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[27].position", pointLightPositions[27]);
        ourShader.setVec3("pointLights[27].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[27].intensity", 1.5f);

        glm::mat4 lampModel27 = glm::mat4(1.0f);
        lampModel27 = glm::translate(lampModel27, glm::vec3(-53.76f, 9.45f, -4.30f)); // Posición de la lámpara
        lampModel27 = glm::rotate(lampModel27, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel27 = glm::scale(lampModel27, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel27);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 29 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 29); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[28].position", pointLightPositions[28]);
        ourShader.setVec3("pointLights[28].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[28].intensity", 1.5f);

        glm::mat4 lampModel28 = glm::mat4(1.0f);
        lampModel28 = glm::translate(lampModel28, glm::vec3(-32.9f, 9.45f, 101.04f)); // Posición de la lámpara
        lampModel28 = glm::rotate(lampModel28, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel28 = glm::scale(lampModel28, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel28);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 30 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 30); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[29].position", pointLightPositions[29]);
        ourShader.setVec3("pointLights[29].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[29].intensity", 1.5f);

        glm::mat4 lampModel29 = glm::mat4(1.0f);
        lampModel29 = glm::translate(lampModel29, glm::vec3(-32.9f, 9.45f, 88.03f)); // Posición de la lámpara
        lampModel29 = glm::rotate(lampModel29, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel29 = glm::scale(lampModel29, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel29);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 31 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 31); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[30].position", pointLightPositions[30]);
        ourShader.setVec3("pointLights[30].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[30].intensity", 1.5f);

        glm::mat4 lampModel30 = glm::mat4(1.0f);
        lampModel30 = glm::translate(lampModel30, glm::vec3(-32.9f, 9.45f, 53.79f)); // Posición de la lámpara
        lampModel30 = glm::rotate(lampModel30, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel30 = glm::scale(lampModel30, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel30);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 32 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 32); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[31].position", pointLightPositions[31]);
        ourShader.setVec3("pointLights[31].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[31].intensity", 1.5f);

        glm::mat4 lampModel31 = glm::mat4(1.0f);
        lampModel31 = glm::translate(lampModel31, glm::vec3(-32.9f, 9.45f, 9.15f)); // Posición de la lámpara
        lampModel31 = glm::rotate(lampModel31, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel31 = glm::scale(lampModel31, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel31);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 33 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 33); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[32].position", pointLightPositions[32]);
        ourShader.setVec3("pointLights[32].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[32].intensity", 1.5f);

        glm::mat4 lampModel32 = glm::mat4(1.0f);
        lampModel32 = glm::translate(lampModel32, glm::vec3(-32.9f, 9.45f, -78.20f)); // Posición de la lámpara
        lampModel32 = glm::rotate(lampModel32, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel32 = glm::scale(lampModel32, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel32);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 34 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 34); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[33].position", pointLightPositions[33]);
        ourShader.setVec3("pointLights[33].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[33].intensity", 1.5f);

        glm::mat4 lampModel33 = glm::mat4(1.0f);
        lampModel33 = glm::translate(lampModel33, glm::vec3(-89.7f, 9.45f, -91.04f)); // Posición de la lámpara
        lampModel33 = glm::rotate(lampModel33, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel33 = glm::scale(lampModel33, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel33);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 35 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 35); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[34].position", pointLightPositions[34]);
        ourShader.setVec3("pointLights[34].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[34].intensity", 1.5f);

        glm::mat4 lampModel34 = glm::mat4(1.0f);
        lampModel34 = glm::translate(lampModel34, glm::vec3(-89.7f, 9.45f, -29.80f)); // Posición de la lámpara
        lampModel34 = glm::rotate(lampModel34, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel34 = glm::scale(lampModel34, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel34);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 36 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 36); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[35].position", pointLightPositions[35]);
        ourShader.setVec3("pointLights[35].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[35].intensity", 1.5f);

        glm::mat4 lampModel35 = glm::mat4(1.0f);
        lampModel35 = glm::translate(lampModel35, glm::vec3(-89.7f, 9.45f, 5.02f)); // Posición de la lámpara
        lampModel35 = glm::rotate(lampModel35, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel35 = glm::scale(lampModel35, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel35);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 37 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 37); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[36].position", pointLightPositions[36]);
        ourShader.setVec3("pointLights[36].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[36].intensity", 1.5f);

        glm::mat4 lampModel36 = glm::mat4(1.0f);
        lampModel36 = glm::translate(lampModel36, glm::vec3(-89.7f, 9.45f, 58.03f)); // Posición de la lámpara
        lampModel36 = glm::rotate(lampModel36, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel36 = glm::scale(lampModel36, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel36);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 38 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 38); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[37].position", pointLightPositions[37]);
        ourShader.setVec3("pointLights[37].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[37].intensity", 1.5f);

        glm::mat4 lampModel37 = glm::mat4(1.0f);
        lampModel37 = glm::translate(lampModel37, glm::vec3(-20.8f, 9.45f, -42.87f)); // Posición de la lámpara
        lampModel37 = glm::rotate(lampModel37, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel37 = glm::scale(lampModel37, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel37);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 39 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 39); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[38].position", pointLightPositions[38]);
        ourShader.setVec3("pointLights[38].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[38].intensity", 1.5f);

        glm::mat4 lampModel38 = glm::mat4(1.0f);
        lampModel38 = glm::translate(lampModel38, glm::vec3(-20.8f, 9.45f, -90.87f)); // Posición de la lámpara
        lampModel38 = glm::rotate(lampModel38, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel38 = glm::scale(lampModel38, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel38);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 40 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 40); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[39].position", pointLightPositions[39]);
        ourShader.setVec3("pointLights[39].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[39].intensity", 1.5f);

        glm::mat4 lampModel39 = glm::mat4(1.0f);
        lampModel39 = glm::translate(lampModel39, glm::vec3(-20.8f, 9.45f, 42.30f)); // Posición de la lámpara
        lampModel39 = glm::rotate(lampModel39, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel39 = glm::scale(lampModel39, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel39);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 41 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 41); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[40].position", pointLightPositions[40]);
        ourShader.setVec3("pointLights[40].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[40].intensity", 1.5f);

        glm::mat4 lampModel40 = glm::mat4(1.0f);
        lampModel40 = glm::translate(lampModel40, glm::vec3(3.2f, 9.45f, -58.72f)); // Posición de la lámpara
        lampModel40 = glm::rotate(lampModel40, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel40 = glm::scale(lampModel40, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel40);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 42 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 42); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[41].position", pointLightPositions[41]);
        ourShader.setVec3("pointLights[41].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[41].intensity", 1.5f);

        glm::mat4 lampModel41 = glm::mat4(1.0f);
        lampModel41 = glm::translate(lampModel41, glm::vec3(3.2f, 9.45f, -103.61f)); // Posición de la lámpara
        lampModel41 = glm::rotate(lampModel41, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel41 = glm::scale(lampModel41, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel41);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 43 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 43); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[42].position", pointLightPositions[42]);
        ourShader.setVec3("pointLights[42].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[42].intensity", 1.5f);

        glm::mat4 lampModel42 = glm::mat4(1.0f);
        lampModel42 = glm::translate(lampModel42, glm::vec3(3.2f, 9.45f, -5.84f)); // Posición de la lámpara
        lampModel42 = glm::rotate(lampModel42, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel42 = glm::scale(lampModel42, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel42);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 44 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 44); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[43].position", pointLightPositions[43]);
        ourShader.setVec3("pointLights[43].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[43].intensity", 1.5f);

        glm::mat4 lampModel43 = glm::mat4(1.0f);
        lampModel43 = glm::translate(lampModel43, glm::vec3(3.2f, 9.45f, 87.82f)); // Posición de la lámpara
        lampModel43 = glm::rotate(lampModel43, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel43 = glm::scale(lampModel43, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel43);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 45 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 45); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[44].position", pointLightPositions[44]);
        ourShader.setVec3("pointLights[44].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[44].intensity", 1.5f);

        glm::mat4 lampModel44 = glm::mat4(1.0f);
        lampModel44 = glm::translate(lampModel44, glm::vec3(63.2f, 9.45f, -66.99f)); // Posición de la lámpara
        lampModel44 = glm::rotate(lampModel44, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel44 = glm::scale(lampModel44, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel44);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 46 (Point Light)
        ourShader.setBool("useLightMap", true); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 46); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[45].position", pointLightPositions[45]);
        ourShader.setVec3("pointLights[45].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[45].intensity", 1.5f);

        glm::mat4 lampModel45 = glm::mat4(1.0f);
        lampModel45 = glm::translate(lampModel45, glm::vec3(63.2f, 9.45f, 4.53f)); // Posición de la lámpara
        lampModel45 = glm::rotate(lampModel45, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel45 = glm::scale(lampModel45, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel45);
        lampara.Draw(ourShader);

        // Renderizar la lámpara 47 (Point Light)
        ourShader.setBool("useLightMap", false); // No usa Light Map
        ourShader.setBool("enableLighting", true); // Activar luces
        ourShader.setInt("numPointLights", 47); // Solo esta lámpara tiene luz puntual
        ourShader.setVec3("pointLights[46].position", pointLightPositions[46]);
        ourShader.setVec3("pointLights[46].color", glm::vec3(1.0f, 0.8f, 0.6f));
        ourShader.setFloat("pointLights[46].intensity", 1.5f);

        glm::mat4 lampModel46 = glm::mat4(1.0f);
        lampModel46 = glm::translate(lampModel46, glm::vec3(63.2f, 9.45f, 112.46f)); // Posición de la lámpara
        lampModel46 = glm::rotate(lampModel46, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel46 = glm::scale(lampModel46, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel46);
        lampara.Draw(ourShader);

        glm::mat4 lampModel_2 = glm::mat4(1.0f);
        lampModel_2 = glm::translate(lampModel_2, glm::vec3(-31.51f, 4.2f, 30.06f)); // Posición de la lámpara
        lampModel_2 = glm::rotate(lampModel_2, glm::radians(270.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotar 45 grados en Y
        lampModel_2 = glm::scale(lampModel_2, glm::vec3(2.5f, 2.5f, 2.5f)); // Ajusta el tamaño si es muy grande o pequeño
        ourShader.setMat4("model", lampModel_2);
        lampara2.Draw(ourShader);


        // glfw: swap buffers and poll IO events (keys pressed/released, mouse moved etc.)
        // -------------------------------------------------------------------------------
        glfwSwapBuffers(window);
        glfwPollEvents();
    }


    // Cerrar el socket y limpiar Winsock
    closesocket(clientSocket);
    WSACleanup();
    glfwTerminate();
    return 0;
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
///// new processInput
void processInput(GLFWwindow* window)
{

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        camera.ProcessKeyboard(FORWARD, deltaTime);
        //sendMessage(udpSocket, clientAddr, "forward");
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    {
        camera.ProcessKeyboard(BACKWARD, deltaTime);
        //sendMessage(udpSocket, clientAddr, "backward");
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        camera.ProcessKeyboard(LEFT, deltaTime);
        //sendMessage(udpSocket, clientAddr, "left");
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        camera.ProcessKeyboard(RIGHT, deltaTime);
        //sendMessage(udpSocket, clientAddr, "right");
    }

    // Alternar el estado del cursor con la tecla C
    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS)
    {
        cursorEnabled = !cursorEnabled; // Alternar el estado
        if (cursorEnabled)
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        else
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }


    // Para aumentar el tamaño de la pantalla al maximo o al tamaño por defecto al presionar la tecla E
    static bool ePressed = false;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS && !ePressed)
    {
        ePressed = true;

        if (!isFullscreen)
        {
            // Guardar el tamaño y posición de la ventana actual
            glfwGetWindowSize(window, &windowedWidth, &windowedHeight);
            glfwGetWindowPos(window, &windowedPosX, &windowedPosY);

            // Obtener el monitor principal
            GLFWmonitor* monitor = glfwGetPrimaryMonitor();
            const GLFWvidmode* mode = glfwGetVideoMode(monitor);

            // Cambiar a pantalla completa
            glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, GLFW_DONT_CARE);
        }
        else
        {
            // Restaurar la ventana a su tamaño y posición originales
            glfwSetWindowMonitor(window, NULL, windowedPosX, windowedPosY, windowedWidth, windowedHeight, 0);
        }

        // Cambiar el estado
        isFullscreen = !isFullscreen;
    }

    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_RELEASE)
    {
        ePressed = false;
    }
}


// glfw: whenever the window size changed (by OS or user resize) this callback function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}

// glfw: whenever the mouse moves, this callback is called
// -------------------------------------------------------
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

// glfw: whenever the mouse scroll wheel scrolls, this callback is called
// ----------------------------------------------------------------------
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(yoffset);
}


void parseValues(const std::string& input, std::string& firstElement, float values[6])
{
    std::istringstream stream(input);
    std::string token;
    float x = 0, y = 0, z = 0, angle = 0, gameStatus = 0, index;

    // Extraer el primer elemento (string)
    if (std::getline(stream, token, ';')) {
        firstElement = token;
    }
    else {
        std::cerr << "Error al extraer el primer elemento (string)." << std::endl;
        return;
    }

    // Extraer los tres flotantes separados por ";"
    if (stream >> x >> std::ws && stream.get() == ';' &&
        stream >> y >> std::ws && stream.get() == ';' &&
        stream >> z >> std::ws && stream.get() == ';' &&
        stream >> angle >> std::ws && stream.get() == ';' &&
        stream >> gameStatus >> std::ws && stream.get() == ';' &&
        stream >> index) {
        // Éxito al extraer los flotantes
    }
    else {
        std::cerr << "Error al analizar los flotantes en la cadena." << std::endl;
        return;
    }

    // Almacenar los flotantes en el arreglo
    values[0] = x;
    values[1] = y;
    values[2] = z;
    values[3] = angle;
    values[4] = gameStatus;
    values[5] = index;
}


bool createClientSocket(SOCKET& clientSocket, struct sockaddr_in& serverAddr)
{
    WSADATA wsaData;
    // Inicializar Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed." << std::endl;
        return false;
    }

    // Crear el socket
    if ((clientSocket = socket(AF_INET, SOCK_DGRAM, 0)) == INVALID_SOCKET) {
        std::cerr << "Socket creation failed." << std::endl;
        WSACleanup();
        return false;
    }

    // Configurar la dirección del servidor
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);


    // Verificar si la conversión de IP es exitosa
    if (inet_pton(AF_INET, SERVER_IP, &serverAddr.sin_addr) <= 0) {
        std::cerr << "Invalid address / Address not supported." << std::endl;
        closesocket(clientSocket);
        WSACleanup();
        return false;
    }

    return true;
}


bool recvMessage(SOCKET& clientSocket, struct sockaddr_in& serverAddr, char* buffer)
{
    int lenAux = sizeof(serverAddr);
    int recvLen = recvfrom(clientSocket, buffer, BUFFER_SIZE, 0, (struct sockaddr*)&serverAddr, &lenAux);
    if (recvLen == SOCKET_ERROR) {
        std::cerr << "recvfrom failed." << std::endl;
        return 1;
    }

    buffer[recvLen] = '\0';
    return true;
}


bool analyzeCollision(glm::vec3 pos)
{
    ///delimitadores mapa////////
    if (pos.x <= -123.31f)
        return true;
    if (pos.x >= 120.0f)
        return true;
    if (pos.z >= 120.94f)
        return true;
    if (pos.z <= -122.0f)
        return true;
    /////colisiones daniel////////
    if ((pos.x >= -8.1f && pos.x <= 5.5f) && (pos.z >= 3.2f && pos.z <= 6.0f))
        return true;
    if ((pos.x >= 2.9f && pos.x <= 6.5f) && (pos.z >= -7.45f && pos.z <= 4.6f))
        return true;
    if ((pos.x >= -9.1f && pos.x <= -5.84f) && (pos.z >= -6.87f && pos.z <= 5.3f))
        return true;
    if ((pos.x >= -20.73 && pos.x <= 5.78f) && (pos.z >= -44.92f && pos.z <= -41.81f))
        return true;
    ///////////nuevo codigo//////////////////
    if ((pos.x >= -32.76 && pos.x <= -29.83f) && (pos.z >= -8.3371f && pos.z <= 30.0f))
        return true;
    if ((pos.x >= -32.0f && pos.x <= -18.263f) && (pos.z >= 27.1f && pos.z <= 30.0f))
        return true;
    if ((pos.x >= -21.06f && pos.x <= -17.67f) && (pos.z >= 26.7f && pos.z <= 53.8f))
        return true;
    if ((pos.x >= -32.98f && pos.x <= -19.8f) && (pos.z >= 50.7f && pos.z <= 54.2f))
        return true;
    if ((pos.x >= -33.0f && pos.x <= -29.7f) && (pos.z >= 50.8f && pos.z <= 89.53f))
        return true;
    if ((pos.x >= -56.86f && pos.x <= -53.62f) && (pos.z >= -9.01f && pos.z <= 42.01f))
        return true;
    if ((pos.x >= -68.633f && pos.x <= -55.1f) && (pos.z >= 39.129f && pos.z <= 42.03f))
        return true;
    if ((pos.x >= -68.86f && pos.x <= -65.5f) && (pos.z >= 39.123f && pos.z <= 66.56f))
        return true;
    if ((pos.x >= -69.86f && pos.x <= -53.92f) && (pos.z >= 62.91f && pos.z <= 66.412f))
        return true;
    if ((pos.x >= -56.8f && pos.x <= -53.8f) && (pos.z >= 64.91f && pos.z <= 112.7f))
        return true;
    if ((pos.x >= -115.84f && pos.x <= -54.01f) && (pos.z >= 110.611f && pos.z <= 114.005f))
        return true;
    if ((pos.x >= -81.081f && pos.x <= -77.82f) && (pos.z >= 74.717f && pos.z <= 90.014f))
        return true;
    if ((pos.x >= -104.806f && pos.x <= -79.0f) && (pos.z >= 75.27f && pos.z <= 78.2f))
        return true;
    if ((pos.x >= -104.848f && pos.x <= -101.226f) && (pos.z >= 63.51f && pos.z <= 79.01f))
        return true;
    if ((pos.x >= -116.838f && pos.x <= -103.5f) && (pos.z >= 62.91f && pos.z <= 66.334f))
        return true;
    if ((pos.x >= -116.838f && pos.x <= -113.2f) && (pos.z >= 39.29f && pos.z <= 65.9f))
        return true;
    if ((pos.x >= -116.81f && pos.x <= -102.01f) && (pos.z >= 39.25f && pos.z <= 41.97f))
        return true;
    if ((pos.x >= -104.92f && pos.x <= -101.60f) && (pos.z >= 27.1f && pos.z <= 42.26f))
        return true;
    if ((pos.x >= -104.92f && pos.x <= -90.1f) && (pos.z >= 27.01f && pos.z <= 30.17f))
        return true;
    if ((pos.x >= -81.1f && pos.x <= -77.5f) && (pos.z >= 15.13f && pos.z <= 29.88f))
        return true;
    if ((pos.x >= -92.9f && pos.x <= -77.5f) && (pos.z >= 14.99f && pos.z <= 18.53f))
        return true;
    if ((pos.x >= -93.01f && pos.x <= -89.8f) && (pos.z >= 3.01f && pos.z <= 18.3f))
        return true;
    if ((pos.x >= -104.95f && pos.x <= -90.8f) && (pos.z >= 3.01f && pos.z <= 6.1f))
        return true;
    if ((pos.x >= -105.1f && pos.x <= -101.63f) && (pos.z >= -9.34f && pos.z <= 6.1f))
        return true;
    if ((pos.x >= -116.8f && pos.x <= -113.71f) && (pos.z >= 15.71f && pos.z <= 30.4f))
        return true;
    if ((pos.x >= -92.85f && pos.x <= -89.49f) && (pos.z >= 51.45f && pos.z <= 65.78f))
        return true;
    if ((pos.x >= -81.11f && pos.x <= -77.51f) && (pos.z >= 39.45f && pos.z <= 53.51f))
        return true;
    if ((pos.x >= -116.77f && pos.x <= -102.06f) && (pos.z >= 86.96f && pos.z <= 90.46f))
        return true;
    if ((pos.x >= -8.94f && pos.x <= -5.588f) && (pos.z >= 50.91f && pos.z <= 78.48f))
        return true;
    if ((pos.x >= -33.11f && pos.x <= -29.42f) && (pos.z >= 98.53f && pos.z <= 114.14f))
        return true;
    if ((pos.x >= -33.11f && pos.x <= -5.31f) && (pos.z >= 98.53f && pos.z <= 102.4f))
        return true;
    if ((pos.x >= -8.94f && pos.x <= -5.34f) && (pos.z >= 99.072f && pos.z <= 114.55f))
        return true;
    if ((pos.x >= -8.94f && pos.x <= 29.74f) && (pos.z >= 110.7f && pos.z <= 114.45f))
        return true;
    if ((pos.x >= -9.39f && pos.x <= 6.35f) && (pos.z >= 74.77f && pos.z <= 78.33f))
        return true;

    //////////////////////////
    ///////colisiones juan/////////
    if ((pos.x >= 4.621f && pos.x <= 30) && (pos.z >= 15.26 && pos.z <= 18))
        return true;
    if ((pos.x >= 27.30 && pos.x <= 30) && (pos.z >= 3.20 && pos.z <= 18))
        return true;
    if ((pos.x >= 27.30 && pos.x <= 41.35) && (pos.z >= 3.10 && pos.z <= 6))
        return true;
    if ((pos.x >= 51.35 && pos.x <= 66) && (pos.z >= 15.15 && pos.z <= 18))
        return true;
    if ((pos.x >= 51.35 && pos.x <= 54) && (pos.z >= 15.20 && pos.z <= 30))
        return true;
    if ((pos.x >= 39.35 && pos.x <= 54) && (pos.z >= 27.25 && pos.z <= 30))
        return true;
    if ((pos.x >= 39.35 && pos.x <= 42) && (pos.z >= 27.25 && pos.z <= 42))
        return true;
    if ((pos.x >= 15.35 && pos.x <= 42) && (pos.z >= 39.25 && pos.z <= 42))
        return true;
    if ((pos.x >= 15.25 && pos.x <= 18) && (pos.z >= 39.25 && pos.z <= 66))
        return true;
    if ((pos.x >= 15.25 && pos.x <= 30) && (pos.z >= 63.25 && pos.z <= 66))
        return true;
    if ((pos.x >= 27.25 && pos.x <= 30) && (pos.z >= 63.25 && pos.z <= 102))
        return true;
    if ((pos.x >= 27.25 && pos.x <= 42.10) && (pos.z >= 99.25 && pos.z <= 102))
        return true;
    if ((pos.x >= 39.25 && pos.x <= 42) && (pos.z >= 99.25 && pos.z <= 114))
        return true;
    if ((pos.x >= 39.25 && pos.x <= 66.10) && (pos.z >= 111.25 && pos.z <= 114))
        return true;
    if ((pos.x >= 63.35 && pos.x <= 66.10) && (pos.z >= 99.25 && pos.z <= 114))
        return true;
    if ((pos.x >= 63.35 && pos.x <= 78.10) && (pos.z >= 99.25 && pos.z <= 102))
        return true;
    if ((pos.x >= 75.25 && pos.x <= 78) && (pos.z >= 51.25 && pos.z <= 102))
        return true;
    if ((pos.x >= 75.25 && pos.x <= 90) && (pos.z >= 51.25 && pos.z <= 54))
        return true;
    if ((pos.x >= 87.25 && pos.x <= 90) && (pos.z >= 39.60 && pos.z <= 54))
        return true;
    if ((pos.x >= 87.25 && pos.x <= 90) && (pos.z >= 15.60 && pos.z <= 29.50))
        return true;
    if ((pos.x >= 63.75 && pos.x <= 77.60) && (pos.z >= 39.25 && pos.z <= 42))
        return true;
    if ((pos.x >= 51.30 && pos.x <= 65.70) && (pos.z >= 51.25 && pos.z <= 54))
        return true;
    if ((pos.x >= 51.25 && pos.x <= 54) && (pos.z >= 51.25 && pos.z <= 89.55))
        return true;

    if ((pos.x >= 111.25 && pos.x <= 114) && (pos.z >= 15.65 && pos.z <= 30))
        return true;
    if ((pos.x >= 99.30 && pos.x <= 114) && (pos.z >= 27.25 && pos.z <= 30))
        return true;
    if ((pos.x >= 99.25 && pos.x <= 102) && (pos.z >= 27.25 && pos.z <= 41.60))
        return true;
    if ((pos.x >= 99.25 && pos.x <= 102) && (pos.z >= 51.60 && pos.z <= 78))
        return true;
    if ((pos.x >= 99.25 && pos.x <= 114.10) && (pos.z >= 75.25 && pos.z <= 78))
        return true;
    if ((pos.x >= 111.25 && pos.x <= 114) && (pos.z >= 75.25 && pos.z <= 102))
        return true;
    if ((pos.x >= 99.30 && pos.x <= 114) && (pos.z >= 99.25 && pos.z <= 102))
        return true;
    if ((pos.x >= 99.25 && pos.x <= 102) && (pos.z >= 99.25 && pos.z <= 114))
        return true;
    if ((pos.x >= 87.75 && pos.x <= 102) && (pos.z >= 111.25 && pos.z <= 114))
        return true;
    if ((pos.x >= 63.30f && pos.x <= 66) && (pos.z >= -7.26 && pos.z <= 16.70))
        return true;

    ////////////////colisiones jhonny/////////////////
    if ((pos.x >= -31.56f && pos.x <= -7.49f) && (pos.z >= -9.46f && pos.z <= -6.70f))
        return true;
    if ((pos.x >= 4.26f && pos.x <= 16.35f) && (pos.z >= -21.24f && pos.z <= -17.24f))
        return true;
    if ((pos.x >= 29.07f && pos.x <= 41.71f) && (pos.z >= -20.1f && pos.z <= -17.34f))
        return true;
    if ((pos.x >= 39.5f && pos.x <= 42.5f) && (pos.z >= -17.33f && pos.z <= 5.34f))  //Vertical
        return true;
    if ((pos.x >= 26.83f && pos.x <= 31.22f) && (pos.z >= -43.43f && pos.z <= -19.38f))  //Vertical
        return true;
    if ((pos.x >= 27.0f && pos.x <= 42.64f) && (pos.z >= -45.21f && pos.z <= -41.62f))
        return true;
    if ((pos.x >= 38.77f && pos.x <= 42.64f) && (pos.z >= -55.48f && pos.z <= -43.45f))
        return true;
    if ((pos.x >= 40.26f && pos.x <= 51.97f) && (pos.z >= -57.37f && pos.z <= -53.47f))
        return true;
    if ((pos.x >= 52.45f && pos.x <= 65.20f) && (pos.z >= -45.29f && pos.z <= -41.43f))
        return true;
    if ((pos.x >= 62.80f && pos.x <= 66.61f) && (pos.z >= -43.60f && pos.z <= -31.01f))
        return true;
    if ((pos.x >= 64.44f && pos.x <= 76.88f) && (pos.z >= -33.35f && pos.z <= -29.42f))
        return true;
    if ((pos.x >= 64.09f && pos.x <= 113.07f) && (pos.z >= -9.31f && pos.z <= -5.49f))
        return true;
    if ((pos.x >= 110.79f && pos.x <= 114.65f) && (pos.z >= -32.15f && pos.z <= -6.58f))
        return true;
    if ((pos.x >= 98.87f && pos.x <= 114.58f) && (pos.z >= -33.35f && pos.z <= -29.42f))
        return true;
    if ((pos.x >= 98.89f && pos.x <= 102.5f) && (pos.z >= -55.86f && pos.z <= -30.78f))
        return true;
    if ((pos.x >= 76.60f && pos.x <= 102.5f) && (pos.z >= -57.28f && pos.z <= -53.43f))
        return true;
    if ((pos.x >= 74.71f && pos.x <= 78.60f) && (pos.z >= -67.57f && pos.z <= -54.89f))
        return true;
    if ((pos.x >= 63.84f && pos.x <= 77.14f) && (pos.z >= -69.36f && pos.z <= -65.45f))
        return true;
    if ((pos.x >= 62.80f && pos.x <= 66.63f) && (pos.z >= -80.17f && pos.z <= -66.59f))
        return true;
    if ((pos.x >= 27.88f && pos.x <= 65.07f) && (pos.z >= -81.04f && pos.z <= -77.63f))
        return true;
    if ((pos.x >= 26.81f && pos.x <= 30.47f) && (pos.z >= -79.80f && pos.z <= -66.51f))
        return true;
    if ((pos.x >= 16.26f && pos.x <= 29.45f) && (pos.z >= -69.31f && pos.z <= -65.43f))
        return true;
    if ((pos.x >= 110.71f && pos.x <= 114.66f) && (pos.z >= -92.02f && pos.z <= -54.98f))
        return true;
    if ((pos.x >= 99.74f && pos.x <= 113.48f) && (pos.z >= -93.35f && pos.z <= -89.41f))
        return true;
    if ((pos.x >= 98.75f && pos.x <= 102.62f) && (pos.z >= -116.13f && pos.z <= -90.53f))
        return true;
    if ((pos.x >= 63.90f && pos.x <= 101.51f) && (pos.z >= -117.31f && pos.z <= -113.41f))
        return true;
    if ((pos.x >= 62.80f && pos.x <= 66.57f) && (pos.z >= -116.28f && pos.z <= -102.68f))
        return true;
    if ((pos.x >= 27.83f && pos.x <= 65.56f) && (pos.z >= -105.35f && pos.z <= -101.46f))
        return true;
    if ((pos.x >= 26.81f && pos.x <= 30.64f) && (pos.z >= -115.75f && pos.z <= -102.51f))
        return true;
    if ((pos.x >= 74.72f && pos.x <= 78.85f) && (pos.z >= -103.77f && pos.z <= -91.10f))
        return true;
    if ((pos.x >= 86.75f && pos.x <= 90.63f) && (pos.z >= -91.79f && pos.z <= -78.90f))
        return true;

    if ((pos.x >= -21.13f && pos.x <= -17.35f) && (pos.z >= -44.96f && pos.z <= -30.62f))
        return true;
    if ((pos.x >= -31.68f && pos.x <= -18.36f) && (pos.z >= -33.32f && pos.z <= -29.48f))
        return true;
    if ((pos.x >= 2.74f && pos.x <= 6.63f) && (pos.z >= -68.26f && pos.z <= -43.12f))
        return true;
    if ((pos.x >= -7.57f && pos.x <= 5.59f) && (pos.z >= -69.24f && pos.z <= -65.39f))
        return true;

    if ((pos.x >= -55.72f && pos.x <= -42.56f) && (pos.z >= -33.28f && pos.z <= -29.31f))
        return true;
    if ((pos.x >= -45.27f && pos.x <= -41.40f) && (pos.z >= -56.19f && pos.z <= -30.52f))
        return true;
    if ((pos.x >= -44.05f && pos.x <= -30.36f) && (pos.z >= -57.34f && pos.z <= -53.41f))
        return true;
    if ((pos.x >= -33.26f && pos.x <= -29.29f) && (pos.z >= -80.07f && pos.z <= -54.46f))
        return true;
    if ((pos.x >= -32.13f && pos.x <= -18.49f) && (pos.z >= -81.29f && pos.z <= -77.24f))
        return true;
    if ((pos.x >= -21.13f && pos.x <= -17.26f) && (pos.z >= -92.34f && pos.z <= -78.49f))
        return true;
    if ((pos.x >= -20.11f && pos.x <= 5.61f) && (pos.z >= -93.31f && pos.z <= -89.41f))
        return true;
    if ((pos.x >= 2.73f && pos.x <= 6.65f) && (pos.z >= -116.27f && pos.z <= -90.77f))
        return true;
    if ((pos.x >= -32.15f && pos.x <= 5.65f) && (pos.z >= -117.32f && pos.z <= -113.47f))
        return true;
    if ((pos.x >= -33.21f && pos.x <= -29.39f) && (pos.z >= -116.13f && pos.z <= -102.69f))
        return true;
    if ((pos.x >= -56.24f && pos.x <= -30.35f) && (pos.z >= -105.36f && pos.z <= -101.44f))
        return true;
    if ((pos.x >= -57.22f && pos.x <= -53.33f) && (pos.z >= -116.07f && pos.z <= -102.45f))
        return true;
    if ((pos.x >= -116.25f && pos.x <= -54.41f) && (pos.z >= -117.43f && pos.z <= -113.42f))
        return true;
    if ((pos.x >= -117.23f && pos.x <= -113.40f) && (pos.z >= -116.30f && pos.z <= -102.94f))
        return true;

    if ((pos.x >= -55.65f && pos.x <= -43.06f) && (pos.z >= -81.32f && pos.z <= -77.50f))
        return true;
    if ((pos.x >= -67.55f && pos.x <= -54.93f) && (pos.z >= -93.29f && pos.z <= -89.39f))
        return true;

    if ((pos.x >= -68.08f && pos.x <= -54.48f) && (pos.z >= -9.37f && pos.z <= -5.43f))
        return true;
    if ((pos.x >= -69.18f && pos.x <= -65.31f) && (pos.z >= -20.12f && pos.z <= -6.44f))
        return true;
    if ((pos.x >= -92.08f && pos.x <= -66.33f) && (pos.z >= -21.27f && pos.z <= -17.47f))
        return true;
    if ((pos.x >= -93.27f && pos.x <= -89.39f) && (pos.z >= -44.11f && pos.z <= -18.53f))
        return true;
    if ((pos.x >= -92.21f && pos.x <= -66.50f) && (pos.z >= -45.32f && pos.z <= -41.46f))
        return true;
    if ((pos.x >= -69.23f && pos.x <= -65.38f) && (pos.z >= -68.26f && pos.z <= -42.48f))
        return true;
    if ((pos.x >= -92.15f && pos.x <= -66.45f) && (pos.z >= -69.33f && pos.z <= -65.44f))
        return true;
    if ((pos.x >= -93.27f && pos.x <= -89.29f) && (pos.z >= -92.22f && pos.z <= -66.68f))
        return true;
    if ((pos.x >= -116.17f && pos.x <= -90.54f) && (pos.z >= -93.35f && pos.z <= -89.47f))
        return true;
    if ((pos.x >= -117.26f && pos.x <= -113.32f) && (pos.z >= -92.25f && pos.z <= -6.74f))
        return true;
    if ((pos.x >= -116.19f && pos.x <= -102.41f) && (pos.z >= -9.32f && pos.z <= -5.48f))
        return true;
    /////////////////////////////////////////////////////
    return false;
}


bool analyzeCubePos(glm::vec3 pos)
{
    if ((pos.x >= -63.995f && pos.x <= -59.02f) && (pos.z >= -100.86f && pos.z <= -96.5f))
        return true;
    if ((pos.x >= -2.99f && pos.x <= 1.725f) && (pos.z >= -99.018f && pos.z <= -94.246f))
        return true;
    if ((pos.x >= -86.41f && pos.x <= -81.92f) && (pos.z >= 78.21f && pos.z <= 83.64f))
        return true;
    if ((pos.x >= -110.67f && pos.x <= -105.65f) && (pos.z >= 33.01f && pos.z <= 37.54f))
        return true;
    if ((pos.x >= -76.17f && pos.x <= -71.58f) && (pos.z >= -54.46f && pos.z <= -49.67f))
        return true;
    if ((pos.x >= 103.435f && pos.x <= 108.04f) && (pos.z >= -38.84f && pos.z <= -33.98f))
        return true;
    if ((pos.x >= 79.68f && pos.x <= 84.64f) && (pos.z >= -99.56f && pos.z <= -94.42f))
        return true;
    if ((pos.x >= 67.87f && pos.x <= 72.66f) && (pos.z >= 103.87f && pos.z <= 108.96f))
        return true;
    if ((pos.x >= 103.91f && pos.x <= 108.396f) && (pos.z >= 32.81f && pos.z <= 37.24f))
        return true;
    return false;
}