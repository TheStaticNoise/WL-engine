#Main info:

WLBL is a Object Oriented Language, A non programming one, so you can't script using it, its made for initial world declaration
Most of types are Implementation Defined, just as functions, but, by standard, every WLBL parser must follow those rules (such
as syntax and main composition, but they can have their own quirks).

#Syntax:
SET {obj} {stat} {value} - set flag, example: SET renderer type '2D'
DEFINE {x}: {y} - Makes an object with name of {x}, type of {y}
{X}.{fn} use {X} Object's function

#Types:
Renderer - renderer data object, accessed always, can be only 1, defines current map, type (maybe it'll have even 2.5D native or combined) and so on
map - general map object, contains objects and data
objectLoader - loads 2d/3d models

#Code example:

DEFINE MAP:map

DEFINE OBJ_MAP:objectLoader
OBJ_MAP.LoadObjList(format: any)("ObjList.txt")

MAP.SpawnAtRegister(OBJ_MAP.get("Floor.obj"), Vec3:0|0|0, "floor")
MAP.setColor("floor", 0xFFFFFF)
