.PHONY: comp
comp:
	mkdir ../../release -p 
	gcc -c ../../external/glad/src/gl.c -o ../../release/glad_gl.o
	g++ main.cpp ../../release/glad_gl.o -lGL -lglfw -o ../../release/wl_engine.o
	echo "WL engine compiled"
