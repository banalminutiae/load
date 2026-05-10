@echo off
IF not exist build mkdir build
pushd build
call cl /std:c++20 /Od /nologo /FC /Z7 ..\main.cpp /Fe:main.exe
popd
build\main.exe
