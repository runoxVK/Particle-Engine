#ifndef SDLAPP_H
#define SDLAPP_H

#include "SDL3/SDL_events.h"
#include "SDL3/SDL_init.h"
#include "SDL3/SDL_keyboard.h"
#include "SDL3/SDL_log.h"
#include "SDL3/SDL_mouse.h"
#include "SDL3/SDL_pixels.h"
#include "SDL3/SDL_rect.h"
#include "SDL3/SDL_render.h"
#include "SDL3/SDL_stdinc.h"
#include "SDL3/SDL_surface.h"
#include "SDL3/SDL_timer.h"
#include "SDL3/SDL_video.h"
#include <SDL3/SDL.h>
//https://wiki.libsdl.org/SDL3/FrontPage
#include <iostream>
#include <string>
#include <vector>

#include "GameVars.h"
#include "Water.h"
#include "World.h"
#include "Camera.h"
#include "Sand.h"
#include "Stone.h"
#include "RigidBodyManager.h"


class SDLApplication{

    public:
        SDL_Window*   window;
        SDL_Renderer* renderer;
        SDL_Texture*  texture; // world pixels live here on the GPU

        //A reference to the world
        World& world;

        Camera camera;

        // Mouse Position x and y
        int posX = 0;
        int posY = 0;
        bool isPressed = false;

        int selectedMaterial = 1; // 1=sand  2=water  3=stone  4=rigid body
        int brushSize = 3;        // square brush, odd numbers only
        bool justPressed = false; // true only on the frame the mouse button first goes down

        RigidBodyManager* rbManager = nullptr; // set by GameManager after construction

        // Constructor --> world = gameWorld via initializer
        SDLApplication(World& gameWorld) : world(gameWorld){
            if(!SDL_Init(SDL_INIT_VIDEO)){
                SDL_Log("Failed!");
            }

            window = SDL_CreateWindow("Falling Sand", 1028, 1028, SDL_WINDOW_RESIZABLE);

            if (!window) {
                SDL_Log("Window failed: %s", SDL_GetError());
                SDL_Quit();
            }

            renderer = SDL_CreateRenderer(window, nullptr);
            if(renderer == nullptr){
                SDL_Log("Renderer Failed!");
            }
            else{
                SDL_Log("Renderer: %s", SDL_GetRendererName(renderer));
            }
            SDL_SetRenderVSync(renderer, 1);

            SDL_SetRenderLogicalPresentation(renderer, 1028, 1028, SDL_LOGICAL_PRESENTATION_LETTERBOX);

            // One pixel per world cell — nearest-neighbor keeps pixels crisp when zoomed
            texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888,
                                        SDL_TEXTUREACCESS_STREAMING,
                                        World::WIDTH, World::HEIGHT);
            SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        }

        // Destructor
        ~SDLApplication(){
            SDL_DestroyTexture(texture);
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            SDL_Quit();
        }

        //SDL Tick
        void SDLTick(){
            Input();
            Update();
            Render();
        }

        // Gather Input
        void Input(){
            SDL_Event event;

            // Pointer into SDL's live keyboard state — valid for the whole function
            const bool* keys = SDL_GetKeyboardState(nullptr);

            int panSpeed = SDL_max(1, 8 / camera.zoom);

            while(SDL_PollEvent(&event)){
                SDL_ConvertEventToRenderCoordinates(renderer, &event);

                if(event.type == SDL_EVENT_QUIT){
                    isRunning = false;
                }

                else if (event.type == SDL_EVENT_KEY_DOWN){
                    SDL_Log("Key Pressed");

                    // Material selection
                    if(keys[SDL_SCANCODE_K]){ SDL_Log("Sand Mode");       selectedMaterial = 1; }
                    if(keys[SDL_SCANCODE_L]){ SDL_Log("Water Mode");      selectedMaterial = 2; }
                    if(keys[SDL_SCANCODE_J]){ SDL_Log("Stone Mode");      selectedMaterial = 3; }
                    if(keys[SDL_SCANCODE_B]){ SDL_Log("Rigid Body Mode"); selectedMaterial = 4; }

                    // Brush size — clamp to odd numbers so there's always a clear center cell
                    if(keys[SDL_SCANCODE_RIGHTBRACKET] && brushSize < 15) brushSize += 2;
                    if(keys[SDL_SCANCODE_LEFTBRACKET]  && brushSize > 1)  brushSize -= 2;
                }

                else if (event.type == SDL_EVENT_MOUSE_MOTION){
                    posX = int(event.motion.x);
                    posY = int(event.motion.y);
                }

                else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN){
                    SDL_Log("Mouse Pressed");
                    isPressed   = true;
                    justPressed = true;
                }

                else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP){
                    isPressed = false;
                }

                // Mouse Wheel -> Zoom toward the cursor
                else if (event.type == SDL_EVENT_MOUSE_WHEEL){

                    int cellX = camera.getCellX(posX);
                    int cellY = camera.getCellY(posY);

                    bool zoomChanged = false;
                    if (event.wheel.y > 0 && camera.zoom < 16){
                        camera.zoom *= 2;
                        zoomChanged = true;
                    }
                    else if (event.wheel.y < 0 && camera.zoom > 1){
                        camera.zoom /= 2;
                        zoomChanged = true;
                    }

                    // Keep the same cell under the cursor after zoom
                    if (zoomChanged){
                        camera.camX = cellX - posX / camera.zoom;
                        camera.camY = cellY - posY / camera.zoom;
                    }
                }
            }

            // Pan is checked every frame, not just on keydown, so the camera moves smoothly while held
            if(keys[SDL_SCANCODE_W]) camera.camY -= panSpeed;
            if(keys[SDL_SCANCODE_S]) camera.camY += panSpeed;
            if(keys[SDL_SCANCODE_A]) camera.camX -= panSpeed;
            if(keys[SDL_SCANCODE_D]) camera.camX += panSpeed;
        }

        void Update(){

            camera.clamp();

            // Material 4 (rigid body) is spawned as a one-shot by GameManager, not painted here
            if(isPressed && selectedMaterial < 4){
                int cx = camera.getCellX(posX);
                int cy = camera.getCellY(posY);
                int r  = brushSize / 2;

                // Stamp a square brush centered on the cursor
                for(int dy = -r; dy <= r; dy++){
                    for(int dx = -r; dx <= r; dx++){
                        if     (selectedMaterial == 1) Sand::spawn(world,  cx+dx, cy+dy);
                        else if(selectedMaterial == 2) Water::spawn(world, cx+dx, cy+dy);
                        else if(selectedMaterial == 3){
                            Stone::spawn(world, cx+dx, cy+dy);
                            // Register with Box2D so rigid bodies collide with this cell
                            if(rbManager) rbManager->registerStoneCell(cx+dx, cy+dy);
                        }
                    }
                }
            }

        }

        void Render(){

            // Lock the texture for direct pixel writes — one pixel per world cell
            void* raw;
            int   pitch;
            SDL_LockTexture(texture, nullptr, &raw, &pitch);
            Uint32* pixels = static_cast<Uint32*>(raw);
            int stride = pitch / sizeof(Uint32); // row width in pixels (may include padding)

            for(int j = 0; j < World::HEIGHT; j++){
                for(int i = 0; i < World::WIDTH; i++){
                    SDL_Color c;
                    int cell = world.getCell(i, j);

                    if     (cell == 1) c = Sand::color(world.getShade(i, j));
                    else if(cell == 2) c = Water::color(world.getShade(i, j));
                    else if(cell == 3) c = Stone::color(world.getShade(i, j));
                    else if(cell == 4) c = RigidBodyManager::cellColor(world.getShade(i, j));
                    else               c = {0xFF, 0xFD, 0xD0, 0xFF}; // background

                    pixels[j * stride + i] = ((Uint32)c.r << 24) | ((Uint32)c.g << 16)
                                           | ((Uint32)c.b <<  8) | c.a;
                }
            }

            SDL_UnlockTexture(texture);

            // Source rect = the slice of world cells visible through the camera
            SDL_FRect src = {
                (float)camera.camX,
                (float)camera.camY,
                (float)(Camera::SCREEN_W / camera.zoom),
                (float)(Camera::SCREEN_H / camera.zoom)
            };
            // Destination = full logical screen; SDL scales src to fill it, giving us zoom for free
            SDL_FRect dst = { 0.0f, 0.0f, (float)Camera::SCREEN_W, (float)Camera::SCREEN_H };

            SDL_RenderTexture(renderer, texture, &src, &dst);
            SDL_RenderPresent(renderer);
        }

};

#endif
