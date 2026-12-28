This project is for my learning purpose so the code has comments that will be uncessary , but its for my understanding 


## Implementaion Ideas 

1. Shift from RGA Algo (maybe and probably) : maybe YATA algorithm or EG- wlaker

2. Run-length chunked nodes and  Tree/Rope data structure and Garbage collection compaction in the engine . Need to verify if there is better approach as well.
3. Erase (word) currently has a complexity of  worst case O(nodes.szie())/ O(n) complexity maybe need to implement a structure that tracks visible-node counts in subtrees, such as an order-statistics tree or implicit treap for RSA method its difficult . maybe ? need to switch ?
4. Garbage collection 


## Commands

Test Code

```
Remove-Item -Recurse -Force core\build
cmake -S core -B core\build -G "MinGW Makefiles"
cmake --build core\build
ctest --test-dir core\build --output-on-failure
```