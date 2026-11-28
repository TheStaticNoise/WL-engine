#pragma once
#include <iostream>
#include <GLFW/glfw3.h>
#include "opengl/GLrend.h"

#define WLENGINE_HANDLE_OPENGL 1
namespace WL_engine {
    namespace render {
        class renderer {
            private:
                GLFWwindow* GLwindow;
                unsigned char current_worker = NULL; // WLENGINE_HANDLE_x
                struct rendererInstance {
                    int (*rendererInit)(int );  // pointer to function taking int, returning int
                    void* (*windowOpen)(int (*) [2], std::string*, unsigned char); // should call set_handle after!
                    int (*drawPixelsBuf)();
                    int (*combineBuf)(/* buffer params */);
                    int (*flipBuffer)(/* buffer params */);
                    int (*closeRender)();
                };
            public:
                void set_worker(unsigned char who) {current_worker = who;}
                unsigned char set_handle(void* handle) {
                    switch (current_worker) {
                        case (WLENGINE_HANDLE_OPENGL):
                            GLwindow = (GLFWwindow *) handle;
                            break;
                        case ((int) NULL):
                            std::cerr << "[WL ENGINE [render.h]] Worker not set! <MED>" << std::endl;
                            return -1;  // lazy way to write 255, I do that //
                        default:
                            std::cerr << "[WL ENGINE [render.h]] Unknown type! <CRIT>" << std::endl;
                            return -2;
                    }
                    return 0;
                }
        };

        int DrawPixelsBuf(unsigned char* buf, int width, int height, int channels);
    }
}
