
#include <algorithm>
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <unordered_set>
#include <vector>

using namespace std;

const int NURSERY_CAPACITY = 5;
const int PROMOTION_THRESHOLD = 2;
const int OLD_LIMIT = 6;

enum Generation { YOUNG, OLD };

struct Object {
  int id;
  int age = 0;
  bool marked = false;

  Generation generation = YOUNG;
  vector<Object*> children;
  bool forwarded = false;
  Object* forwarding = nullptr;

  Object(int id) : id(id) {}
};

vector<Object*> nursery;
vector<Object*> toSpace;
vector<Object*> oldGeneration;
vector<Object*> roots;
unordered_set<Object*> rememberedSet;

Object* findObject(int id) {
  for (Object* obj : nursery) {
    if (obj->id == id) return obj;
  }

  for (Object* obj : oldGeneration) {
    if (obj->id == id) return obj;
  }

  return nullptr;
}

void setChild(Object* parent, Object* child) {
  if (parent == nullptr) return;

  parent->children.push_back(child);

  if (parent->generation == OLD) {
    bool hasYoung = false;

    for (Object* ref : parent->children) {
      if (ref != nullptr && ref->generation == YOUNG) {
        hasYoung = true;
        break;
      }
    }

    if (hasYoung) {
      rememberedSet.insert(parent);
    } else {
      rememberedSet.erase(parent);
    }
  }
}

void setChildById(int parentId, int childId) {
  Object* parent = findObject(parentId);
  Object* child = findObject(childId);

  if (parent == nullptr || child == nullptr) {
    throw runtime_error("Object not found");
  }

  setChild(parent, child);
}

bool hasYoungChildren(Object* obj) {
  for (Object* child : obj->children) {
    if (child != nullptr && child->generation == YOUNG) {
      return true;
    }
  }

  return false;
}

Object* copyYoung(Object* obj, vector<Object*>& promoted) {
  if (obj == nullptr || obj->generation == OLD) {
    return obj;
  }

  if (obj->forwarded) {
    return obj->forwarding;
  }

  Object* newObj = new Object(*obj);
  newObj->age++;
  newObj->marked = false;
  newObj->forwarded = false;
  newObj->forwarding = nullptr;

  if (newObj->age >= PROMOTION_THRESHOLD) {
    newObj->generation = OLD;

    oldGeneration.push_back(newObj);
    promoted.push_back(newObj);
  } else {
    if (toSpace.size() >= NURSERY_CAPACITY) {
      delete newObj;
      throw bad_alloc();
    }

    newObj->generation = YOUNG;
    toSpace.push_back(newObj);
  }

  obj->forwarded = true;
  obj->forwarding = newObj;

  return newObj;
}

void majorGC() {
  cout << "\nMajor GC started\n";

  vector<Object*> stack;

  for (Object* root : roots) {
    if (root != nullptr && root->generation == OLD && !root->marked) {
      root->marked = true;
      stack.push_back(root);
    }
  }

  for (Object* obj : nursery) {
    for (Object* child : obj->children) {
      if (child != nullptr && child->generation == OLD && !child->marked) {
        child->marked = true;
        stack.push_back(child);
      }
    }
  }

  while (!stack.empty()) {
    Object* obj = stack.back();
    stack.pop_back();

    for (Object* child : obj->children) {
      if (child != nullptr && child->generation == OLD && !child->marked) {
        child->marked = true;
        stack.push_back(child);
      }
    }
  }

  vector<Object*> survivors;
  int freed = 0;

  for (Object* obj : oldGeneration) {
    if (obj->marked) {
      obj->marked = false;
      survivors.push_back(obj);
    } else {
      delete obj;
      freed++;
    }
  }

  oldGeneration = survivors;
  rememberedSet.clear();

  for (Object* obj : oldGeneration) {
    if (hasYoungChildren(obj)) {
      rememberedSet.insert(obj);
    }
  }

  cout << "Major GC freed: " << freed << endl;
}

void minorGC() {
  toSpace.clear();

  vector<Object*> promoted;
  unordered_set<Object*> newRemembered;

  for (Object*& root : roots) {
    root = copyYoung(root, promoted);
  }

  for (Object* oldObj : rememberedSet) {
    for (Object*& child : oldObj->children) {
      child = copyYoung(child, promoted);
    }

    if (hasYoungChildren(oldObj)) {
      newRemembered.insert(oldObj);
    }
  }

  size_t scan = 0;
  size_t promotedScan = 0;

  while (scan < toSpace.size() || promotedScan < promoted.size()) {
    if (scan < toSpace.size()) {
      Object* obj = toSpace[scan++];

      for (Object*& child : obj->children) {
        child = copyYoung(child, promoted);
      }
    }

    else {
      Object* obj = promoted[promotedScan++];

      for (Object*& child : obj->children) {
        child = copyYoung(child, promoted);
      }

      if (hasYoungChildren(obj)) {
        newRemembered.insert(obj);
      }
    }
  }

  rememberedSet = newRemembered;
  vector<Object*> oldNursery;
  oldNursery.swap(nursery);
  nursery.swap(toSpace);

  for (Object* obj : oldNursery) {
    delete obj;
  }

  toSpace.clear();

  cout << "Minor GC completed." << endl;
  cout << "Young objects: " << nursery.size() << endl;
  cout << "Old objects: " << oldGeneration.size() << endl;
  cout << "Remembered set: " << rememberedSet.size() << endl;

  if (oldGeneration.size() >= OLD_LIMIT) {
    majorGC();
  }
}

Object* allocateYoung(int id) {
  if (nursery.size() >= NURSERY_CAPACITY) {
    cout << "\nNursery overflow -> Minor GC\n";
    minorGC();
  }

  if (nursery.size() >= NURSERY_CAPACITY) {
    throw bad_alloc();
  }

  Object* obj = new Object(id);
  nursery.push_back(obj);

  return obj;
}

void triggerMinor(int& nextId) {
  while (nursery.size() < NURSERY_CAPACITY) {
    allocateYoung(nextId++);
  }

  allocateYoung(nextId++);
}

void removeRoot(int id) {
  roots.erase(remove_if(roots.begin(), 
              roots.end(),
              [id](Object* obj) { return obj->id == id; }),
              roots.end());
}

void printState() {
  cout << "\nMEMORY STATE" << endl;

  cout << "Nursery: ";
  for (Object* obj : nursery) {
    cout << obj->id << " ";
  }

  cout << "\nOld generation: ";
  for (Object* obj : oldGeneration) {
    cout << obj->id << " ";
  }

  cout << "\nRemembered set: ";
  for (Object* obj : rememberedSet) {
    cout << obj->id << " ";
  }

  cout << "\n";
}

int main() {
  int nextId = 100;

  Object* a = allocateYoung(1);
  Object* b = allocateYoung(2);
  Object* c = allocateYoung(3);
  Object* d = allocateYoung(4);
  allocateYoung(5);

  setChild(a, b);
  setChild(b, c);
  setChild(c, a);
  setChild(c, d);

  roots.push_back(a);
  printState();

  triggerMinor(nextId);
  printState();

  triggerMinor(nextId);
  printState();

  assert(oldGeneration.size() == 4);

  setChildById(4, nextId - 1);

  assert(rememberedSet.size() == 1);

  cout << "\nWrite barrier registered object 4." << endl;

  triggerMinor(nextId);
  printState();

  assert(findObject(101) != nullptr);
  assert(rememberedSet.size() == 1);

  cout << "\nRemembered set test passed." << endl;

  Object* temporary = allocateYoung(200);
  roots.push_back(temporary);

  triggerMinor(nextId);
  triggerMinor(nextId);

  assert(findObject(200) != nullptr);
  assert(findObject(200)->generation == OLD);

  cout << "\nPromotion test passed." << endl;

  printState();

  removeRoot(200);
  majorGC();

  assert(findObject(200) == nullptr);
  assert(findObject(1) != nullptr);
  assert(findObject(4) != nullptr);

  cout << "\nMajor GC test passed." << endl;

  printState();

  for (Object* obj : nursery) {
    delete obj;
  }

  for (Object* obj : oldGeneration) {
    delete obj;
  }

  nursery.clear();
  oldGeneration.clear();
  roots.clear();
  rememberedSet.clear();

  cout << "\nAll tests passed!" << endl;

  return 0;
}
