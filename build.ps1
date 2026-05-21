$ErrorActionPreference = "Stop"

New-Item -ItemType Directory -Force -Path "build" | Out-Null

g++ -std=c++17 -Wall -Wextra -I include src/parking.cpp src/main.cpp -o build/parking_app.exe
g++ -std=c++17 -Wall -Wextra -I include src/parking.cpp tests/test_parking.cpp -o build/parking_tests.exe

Write-Host "Build finished:"
Write-Host "  build/parking_app.exe"
Write-Host "  build/parking_tests.exe"
