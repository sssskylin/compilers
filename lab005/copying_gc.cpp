
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace std;

const int NULL_REF = -1;
const int CAPACITY = 8;
const int MAX_CHILDREN = 4;

struct Object {
  int id = -1;
  int children[MAX_CHILDREN] = {NULL_REF, NULL_REF, NULL_REF, NULL_REF};
  int childCount = 0;

  bool forwarded = false;
  int forwarding = NULL_REF;
};

struct Space {
  vector<Object> objects;
  int free = 0;

  Space(int capacity) : objects(capacity) {}
};

Space fromSpace(CAPACITY);
Space toSpace(CAPACITY);

vector<int> roots;

int allocate(int id) {
  if (fromSpace.free >= (int)fromSpace.objects.size()) {
    throw bad_alloc();
  }

  int index = fromSpace.free++;

  Object obj;
  obj.id = id;

  fromSpace.objects[index] = obj;

  return index;
}

void addChild(int parent, int child) {
  Object& obj = fromSpace.objects[parent];

  if (obj.childCount >= MAX_CHILDREN) {
    throw runtime_error("Too many children");
  }

  obj.children[obj.childCount++] = child;
}

int copy(int oldIndex) {
  if (oldIndex == NULL_REF) {
    return NULL_REF;
  }

  Object& oldObj = fromSpace.objects[oldIndex];

  if (oldObj.forwarded) {
    return oldObj.forwarding;
  }

  if (toSpace.free >= (int)toSpace.objects.size()) {
    throw bad_alloc();
  }

  int newIndex = toSpace.free++;

  Object newObj = oldObj;
  newObj.forwarded = false;
  newObj.forwarding = NULL_REF;

  toSpace.objects[newIndex] = newObj;

  oldObj.forwarded = true;
  oldObj.forwarding = newIndex;

  return newIndex;
}

void collect() {
  toSpace.free = 0;

  vector<int> newRoots;

  try {
    for (int root : roots) {
      newRoots.push_back(copy(root));
    }

    int scan = 0;
    int free = toSpace.free;

    while (scan < free) {
      Object& obj = toSpace.objects[scan];

      for (int i = 0; i < obj.childCount; i++) {
        int child = obj.children[i];

        obj.children[i] = copy(child);
      }

      scan++;
      free = toSpace.free;
    }

    roots = newRoots;
    swap(fromSpace, toSpace);

  } catch (const bad_alloc&) {
    for (int i = 0; i < fromSpace.free; i++) {
      fromSpace.objects[i].forwarded = false;
      fromSpace.objects[i].forwarding = NULL_REF;
    }

    toSpace.free = 0;

    throw runtime_error("GC error: to-space is not large enough");
  }
}

void printHeap() {
  cout << "Heap: ";

  for (int i = 0; i < fromSpace.free; i++) {
    cout << fromSpace.objects[i].id << " ";
  }

  cout << endl;
}

int main() {
  int a = allocate(1);
  int b = allocate(2);
  int c = allocate(3);
  int d = allocate(4);
  int e = allocate(5);
  int f = allocate(6);

  addChild(a, b);
  addChild(b, c);
  addChild(c, a);
  addChild(c, d);

  addChild(e, f);

  roots = {a};

  cout << "Before collection:" << endl;
  printHeap();

  try {
    collect();

    cout << "\nAfter collection:" << endl;
    printHeap();

    cout << "Roots: ";
    for (int root : roots) {
      cout << fromSpace.objects[root].id << " ";
    }
    cout << endl;

    assert(fromSpace.free == 4);

    for (int i = 0; i < fromSpace.free; i++) {
      assert(!fromSpace.objects[i].forwarded);
    }

    for (int i = 0; i < fromSpace.free; i++) {
      Object& obj = fromSpace.objects[i];

      for (int j = 0; j < obj.childCount; j++) {
        int child = obj.children[j];

        assert(child == NULL_REF || (child >= 0 && child < fromSpace.free));
      }
    }

    cout << "\nAll tests passed!" << endl;

  } catch (const exception& e) {
    cerr << e.what() << endl;
    return 1;
  }

  return 0;
}
