#pragma once
#include <string>
using namespace std;

class Person {
  protected:
    string id, name, phone;

  public:
    Person(string i = "", string n = "", string p = "") : id(i), name(n), phone(p) {}
    virtual ~Person() {}

    string getId() const { return id; }
    string getName() const { return name; }
    string getPhone() const { return phone; }

    virtual string getRoleDescription() const = 0;
};


