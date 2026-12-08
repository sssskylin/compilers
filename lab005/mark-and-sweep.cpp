
#include <algorithm>
#include <cassert>
#include <iostream>
#include <unordered_set>
#include <vector>

using namespace std;

struct Object {
  int id;
  bool marked = false;
  vector<Object*> children;

  Object(int id) : id(id) {}
};

vector<Object*> roots;
vector<Object*> heap;

Object* createObject(int id) {
  Object* obj = new Object(id);
  heap.push_back(obj);
  return obj;
}

void mark() {
  vector<Object*> stack;

  for (Object* root : roots) {
    if (root != nullptr && !root->marked) {
      root->marked = true;
      stack.push_back(root);
    }
  }

  while (!stack.empty()) {
    Object* current = stack.back();
    stack.pop_back();

    for (Object* child : current->children) {
      if (child != nullptr && !child->marked) {
        child->marked = true;
        stack.push_back(child);
      }
    }
  }
}

int sweep() {
  unordered_set<Object*> alive;
  vector<Object*> newHeap;
  vector<Object*> garbage;

  for (Object* obj : heap) {
    if (obj->marked) {
      obj->marked = false;
      alive.insert(obj);
      newHeap.push_back(obj);
    } else {
      garbage.push_back(obj);
    }
  }

  for (Object* obj : newHeap) {
    auto& children = obj->children;

    children.erase(remove_if(children.begin(), 
                             children.end(),
                             [&](Object* child) {
                                return child == nullptr || alive.find(child) == alive.end();
                             }),
                             children.end());
  }

  roots.erase(remove_if(roots.begin(), 
                        roots.end(),
                        [&](Object* root) {
                          return root == nullptr || alive.find(root) == alive.end();
                        }),
                        roots.end());

  for (Object* obj : garbage) {
    delete obj;
  }

  heap = newHeap;
  return static_cast<int>(garbage.size());
}

int collect() {
  mark();
  return sweep();
}

void printHeap() {
  cout << "Heap: ";

  for (Object* obj : heap) {
    cout << obj->id << " ";
  }

  cout << endl;
}

int main() {

  Object* a = createObject(1);
  Object* b = createObject(2);
  Object* c = createObject(3);
  Object* d = createObject(4);
  Object* e = createObject(5);
  Object* f = createObject(6);

  a->children = {b};
  b->children = {c};
  c->children = {a, d};

  e->children = {f};

  roots = {a};

  cout << "Before collection:" << endl;
  printHeap();

  int freed = collect();

  cout << "\nAfter collection:" << endl;
  printHeap();

  cout << "Freed objects: " << freed << endl;

  assert(heap.size() == 4);
  assert(freed == 2);

  for (Object* obj : heap) {
    assert(obj->marked == false);

    for (Object* child : obj->children) {
      assert(child != nullptr);
      assert(find(heap.begin(), heap.end(), child) != heap.end());
    }
  }

  cout << "\nAll tests passed!" << endl;

  for (Object* obj : heap) {
    delete obj;
  }

  heap.clear();
  roots.clear();

  return 0;
}
