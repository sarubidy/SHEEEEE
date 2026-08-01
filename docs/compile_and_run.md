g++ -std=c++17 src/main.cpp -Iinclude -Llib -lraylib -lopengl32 -lgdi32 -lwinmm -o bin/jeu.exe
.\bin\jeu.exe

Si Windows ferme l'exe sans message, copie aussi les DLL runtime a cote de `bin\jeu.exe` avant de lancer:

Copy-Item 'C:\Program Files\gcc\x86_64-w64-mingw32\lib\gcc\x86_64-w64-mingw32\16.1.0\libstdc++-6-x64.dll' 'bin\'
Copy-Item 'C:\Program Files\Git\mingw64\bin\libgcc_s_seh-1.dll' 'bin\'
Copy-Item 'C:\Program Files\Git\mingw64\bin\libwinpthread-1.dll' 'bin\'
.\bin\jeu.exe
