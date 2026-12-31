//
// Created by Alienso on 1.8.2024.
//

#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"
#include "Rhythm.h"
#include "gameplay/GameClock.h"

#include "glad/glad.h"
#include "GLFW/glfw3.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "reference/Configuration.h"
#include "InputHandler.h"
#include "reference/Global.h"
#include "sound/BeatOffsetType.h"
#include "manager/BeatManager.h"
#include "manager/EntityRegistry.h"

#include <iostream>

void scrollCallback(GLFWwindow *window, double xoffset, double yoffset) {

}

void GLAPIENTRY glErrorCallback( GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam ){
    if (type != GL_DEBUG_TYPE_ERROR)
        return;
    fprintf( stderr, "GL CALLBACK: %s type = 0x%x, severity = 0x%x, message = %s\n", "** GL ERROR **", type, severity, message );
}

static unsigned int uboAspectFix = 0;

void framebuffer_size_callback(GLFWwindow* window, int width, int height){
    if (width == 0 || height == 0) //Minimized
        return;

    Configuration::windowWidth = width;
    Configuration::windowHeight = height;
    Configuration::aspectRatio = (float)width / (float)height;
    glViewport(0, 0, width, height);

    float aspectFixMatrix[12] = {1.0f / Configuration::aspectRatio, 0, 0, 0, //GLSL aligns vec3 to vec4, so we have to add this extra zeros
                                 0, 1, 0, 0,
                                 0, 0, 1, 0};
    glBindBuffer(GL_UNIFORM_BUFFER, uboAspectFix);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(aspectFixMatrix), aspectFixMatrix);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

void Rhythm::initGlfw(){
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    //glfwWindowHint(GLFW_SAMPLES, 4);

    //window = glfwCreateWindow(Configuration::windowWidth, Configuration::windowHeight, "Rhythm", glfwGetPrimaryMonitor(), nullptr);
    window = glfwCreateWindow(Configuration::windowWidth, Configuration::windowHeight, "Rhythm", nullptr, nullptr);
    if (window == nullptr){
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        exit(1);
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSwapInterval(0); //VSYNC

    GLFWimage images[1] = { GLFWimage{} };
    images[0].pixels = stbi_load("resource/icon.png", &images[0].width, &images[0].height, nullptr, 4); //rgba channels
    glfwSetWindowIcon(window, 1, images);
    stbi_image_free(images[0].pixels);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cout << "Failed to initialize GLAD" << std::endl;
        exit(1);
    }

    glEnable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    //glEnable(GL_MULTISAMPLE);
    //glEnable(GL_CULL_FACE);
    //glEnable(GL_DEPTH_TEST);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glGenBuffers(1, &uboAspectFix);
    glBindBuffer(GL_UNIFORM_BUFFER, uboAspectFix);
    glBufferData(GL_UNIFORM_BUFFER, 48, nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, uboAspectFix);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    framebuffer_size_callback(window, width, height);
}

void Rhythm::initImGui(){
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 460");
    ImGui::StyleColorsDark();
}

void Rhythm::renderImGui(){
    //ImGui still receives clicks while the cursor is captured, so it has to be told to ignore them
    ImGuiIO& io = ImGui::GetIO();
    if (glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED)
        io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
    else
        io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    ImGui::Begin("Hello, world!");

    ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);
    ImGui::Text("Score: %d", Level::score);
    ImGui::Text("Player Pos: %.2f %.2f", entityManager->player.pos().x, entityManager->player.pos().y);
    ImGui::Text("Mouse Pos: %.2f %.2f", Global::crosshair->getPos().x, Global::crosshair->getPos().y);
    //ImGui::Text("Player BB: minX: %.2f, maxX: %.2f, minY: %.2f, maxY: %.2f", entityManager->player.collisionBB.minX, entityManager->player.collisionBB.maxX, entityManager->player.collisionBB.minY, entityManager->player.collisionBB.maxY);
    ImGui::Text("OnGround: %d", Global::player->onGround);

    WeaponBase* weapon = Global::player->currentWeapon;
    ImGui::Text("Ammo: %u/%u%s", weapon->getAmmo(), weapon->getMagazineSize(), weapon->isReloading() ? " reloading" : "");

    if (ImGui::Button("Seek+"))
        soundEngine->seek(10);
    if (ImGui::Button("Seek-"))
        soundEngine->seek(-10);

    ImGui::Checkbox("Render collision boxes", &UiRenderer::showCollisionBoxes);
    ImGui::Checkbox("Render trigger boxes", &UiRenderer::showTriggerBoxes);

    ImGui::Text("ComboPoints: %f", Global::player->comboPoints);
    ImGui::Text("Multiplier: %i", Global::player->rhythmMultiplierIndex);
    ImGui::Text("BeatFrame: %.2f", BeatManager::getCurrentFrame().middle);

    ImGui::End();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void Rhythm::run() {
    init();
    mainLoop();
    cleanup();
}

void Rhythm::init() {
    initGlfw();
    initImGui();

    glEnable( GL_DEBUG_OUTPUT );
    glDebugMessageCallback( glErrorCallback, nullptr );
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    srand((unsigned int)glfwGetTime());

    initAssets();
    initWeapons();

    EntityRegistry::init();

    Global::init();

    inputHandler = new InputHandler(this);
    physicsEngine = new PhysicsEngine();
    soundEngine = new SoundEngine();
    particleManager = new ParticleManager();
    uiRenderer = new UiRenderer();
    entityManager = new EntityManager();

    Global::textureManager = &textureManager;
    Global::tileManager = &tileManager;
    Global::crosshair = &uiRenderer->getCrosshair();
    Global::physicsEngine = physicsEngine;
    Global::camera = new Camera();

    level = new Level("resource/level/long/");
    Global::currentLevel = level;
    Global::camera->snapToPlayer();
}

// TODO move sound to separate thread. In case of high load, it starts to sound very wrong
void Rhythm::mainLoop() {

    lastTime = (float)glfwGetTime();

    while (shouldContinue) {

        shouldContinue = !glfwWindowShouldClose(window);

        //PROFILE_SCOPE("mainLoop");
        glfwPollEvents();

        auto now = (float)glfwGetTime();
        float realDiff = now - lastTime;
        float diff = GameClock::tick(realDiff);

        inputHandler->processKeyboardInput(diff);
        inputHandler->processMouseClickInput();
        inputHandler->processMouseInput();

        BeatManager::onUpdate(realDiff);
        physicsEngine->onUpdate(diff);
        soundEngine->onUpdate(realDiff);
        particleManager->onUpdate(diff);
        entityManager->onUpdate(diff);
        level->onUpdate(diff);
        Global::camera->onUpdate(diff);

        level->onRenderBackground();
        entityManager->onRender();
        particleManager->onRender();
        level->onRenderForeground();
        uiRenderer->onRender();

        lastTime = now;

        renderImGui();
        glfwSwapBuffers(window);
    }
}

void Rhythm::cleanup() {
    delete level; //WARN this has to be cleared before entity manager since both delete from entity manager, so we don't get double free
    delete inputHandler;
    delete uiRenderer;
    delete physicsEngine;
    delete soundEngine;
    delete entityManager;

    delete Global::camera;

    RhythmMultiplier::cleanUp();
    BeatOffsetType::cleanUp();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
}
