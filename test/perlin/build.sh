#!/bin/sh

g++ -I../../include/ -c ../../src/perlin_noise.cpp -o ../../obj/perlin_noise.o
g++ -I../../include/ -c perlin_test.cpp -o ../../obj/perlin_test.o
g++ ../../obj/perlin_test.o ../../obj/perlin_noise.o -o run_test

