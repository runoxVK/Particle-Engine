#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H

#include "GameVars.h"
#include "SDLApplication.h"
#include "Water.h"
#include "Stone.h"
#include "RigidBodyManager.h"

class GameManager{

    public:
        World world;
        SDLApplication app{world};

        bool scanRight = true; // alternates each frame to remove left/right directional bias

        std::vector<RigidBody> bodies;

        GameManager(){ }

        void MainTick(){
            world.clearUpdated();

            for (int y = World::HEIGHT - 1; y >= 0; y--){
                // Flip x scan direction each frame so piles don't drift one way
                if(scanRight){
                    for (int x = 0; x < World::WIDTH; x++){
                        if (Sand::isSand(world, x, y))       Sand::updateSandCells(world, x, y);
                        else if(Water::isWater(world, x, y)) Water::updateWaterCells(world, x, y);
                    }
                } else {
                    for (int x = World::WIDTH - 1; x >= 0; x--){
                        if (Sand::isSand(world, x, y))       Sand::updateSandCells(world, x, y);
                        else if(Water::isWater(world, x, y)) Water::updateWaterCells(world, x, y);
                    }
                }
            }
            scanRight = !scanRight;

            // Rigid bodies after particles so sand settles before bodies sweep through it
            RBManager::update(world, bodies);
        }

        // Main Loop
        void MainLoop(){

            while(isRunning){
                app.Input();

                // Spawn a box on the first frame of a click in rigid body mode
                if(app.justPressed && app.selectedMaterial == 4){
                    float cx = (float)app.camera.getCellX(app.posX);
                    float cy = (float)app.camera.getCellY(app.posY);
                    RBManager::spawnBox(world, bodies, cx, cy, 12, 8);
                }
                app.justPressed = false; // consume regardless so it fires once per click

                app.Update();
                MainTick();
                app.Render();
            }
        }
};



#endif
