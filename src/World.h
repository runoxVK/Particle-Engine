#ifndef WORLD_H
#define WORLD_H

#include <vector>
#include <iostream>
#include <SDL3/SDL.h>


class World{

    public:

        static constexpr int WIDTH = 1028;
        static constexpr int HEIGHT = 1028;

        // 2D world stored as a flat vector
        /* 2D view (WIDTH = 4):         flat vector:
        y=0: [ 0  1  2  3 ]          [0 1 2 3 | 4 5 6 7 | 8 9 10 11]
        y=1: [ 4  5  6  7 ]            row 0     row 1     row 2
        y=2: [ 8  9 10 11 ]
        */

        std::vector<int>     world;
        std::vector<int>     shade;
        std::vector<int>     heat;
        std::vector<uint8_t> updated; // which cells have already moved this frame

        World()
            : world(WIDTH*HEIGHT, 0),
              shade(WIDTH*HEIGHT, 0),
              heat(WIDTH*HEIGHT, 0),
              updated(WIDTH*HEIGHT, 0) {}

        // Access cell
        int getCell(int x, int y) const {
               if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
                   return 100; // out of bounds = barrier
               }
               return world[y * WIDTH + x];
        }

        // Get Cell Direction above/Below
        int getCellYDir(int x, int y, int dir) const {
            int realDir = -dir;
            if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT || y+realDir < 0|| y+realDir >= HEIGHT) {
                return 100;
            }
            return world[(y+realDir) * WIDTH + x];
        }

        // Get Cell Direction Left/Right
        int getCellXDir(int x, int y, int dir) const {
            int realDir = -dir;
            if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT || x+realDir < 0 || x+realDir >= WIDTH) { // was >= HEIGHT (bug: wrong axis)
                return 100;
            }
            return world[y * WIDTH + (x+realDir)];
        }

        // Modify cell safely
        void setCell(int x, int y, int value) {
               if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
                   std::cout << "Coordinates out of bounds";
                   return;
               }
               world[y * WIDTH + x] = value;
           }


        int getShade(int x, int y) const {
               if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
                   return 0;
               }
               return shade[y * WIDTH + x];
           }


        void setShade(int x, int y, int value) {
            if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
                std::cout << "Coordinates out of bounds";
                return;
            }
            shade[y * WIDTH + x] = value;
        }


        // Moves a grain AND its shade to a new spot
        void moveCell(int fromX, int fromY, int toX, int toY) {
            setCell(toX, toY, getCell(fromX, fromY));
            setShade(toX, toY, getShade(fromX, fromY));
            setCell(fromX, fromY, 0);
        }

        // Swap two cells completely (material and shade)
        void swapCell(int ax, int ay, int bx, int by){
            int cellA  = getCell(ax, ay);
            int shadeA = getShade(ax, ay);

            setCell(ax, ay, getCell(bx, by));
            setShade(ax, ay, getShade(bx, by));

            setCell(bx, by, cellA);
            setShade(bx, by, shadeA);
        }


        void setHeat(int x, int y, int value) {
               if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
                   std::cout << "Coordinates out of bounds";
                   return;
               }
               heat[y * WIDTH + x] = value;
           }

        int getHeat(int x, int y) const {
               if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
                   return 0;
               }
               return heat[y * WIDTH + x]; // was world[] (bug: read wrong array)
           }

        // --- Double-update prevention ---

        bool isUpdated(int x, int y) const {
            if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return true;
            return updated[y * WIDTH + x];
        }

        void setUpdated(int x, int y) {
            if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
            updated[y * WIDTH + x] = 1;
        }

        // Called once at the start of each simulation tick
        void clearUpdated() {
            std::fill(updated.begin(), updated.end(), 0);
        }
};




#endif
