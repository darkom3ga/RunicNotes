This project is for my learning purpose so the code has comments that will be uncessary , but its for my understanding 


## Implementaion Ideas 

1. Shift from RGA Algo 
2. Run-length chunked nodes or  Tree/Rope data structure and Garbage collection compaction in the engine . Need to verify if there is better approach as well.

## Commands

Test Code

```
Remove-Item -Recurse -Force core\build
cmake -S core -B core\build -G "MinGW Makefiles"
cmake --build core\build
ctest --test-dir core\build --output-on-failure
```