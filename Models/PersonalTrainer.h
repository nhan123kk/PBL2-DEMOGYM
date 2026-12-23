#pragma once
#include <string>
#include "Person.h"
using namespace std;

class PersonalTrainer : public Person {
  private:
    string specialty, shift, status;

  public:
    PersonalTrainer(string i = "", string n = "", string p = "", string spec = "", string sh = "",
                    string st = "Hoạt động")
        : Person(i, n, p), specialty(spec), shift(sh), status(st) {}

    string getSpecialty() const { return specialty; }
    string getShift() const { return shift; }
    string getStatus() const { return status; }

    string getRoleDescription() const override { return "HLV: " + specialty; }
};
