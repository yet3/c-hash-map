# C HashMap

```c
  HashMap map = HashMap_init(sizeof(int));

  int apple = 100;
  HashMap_set(&map, "apple", &apple);

  int banana = 200;
  HashMap_set(&map, "banana", &banana);

  int kiwi = 300;
  HashMap_set(&map, "kiwi", &kiwi);

  HashMap_remove(&map, "banana");

  HashMap_clear(&map);
  HashMap_free(&map);
```
