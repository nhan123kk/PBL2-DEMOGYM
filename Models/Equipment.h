#pragma once
#include <string>
using namespace std;

class Equipment {
  private:
    string id, name, type, quantity, status;

  public:
    Equipment(string i = "", string n = "", string t = "", string q = "", string s = "")
        : id(i), name(n), type(t), quantity(q), status(s) {}
    string getId() const { return id; }
    string getName() const { return name; }
    string getType() const { return type; }
    string getQuantity() const { return quantity; }
    string getStatus() const { return status; }

};
