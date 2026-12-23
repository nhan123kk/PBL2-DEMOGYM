#pragma once
#include <string>
using namespace std;

class GymClass {
  private:
    string time, className, trainer, room, status;

  public:
    GymClass(string t = "", string n = "", string tr = "", string r = "", string s = "")
        : time(t), className(n), trainer(tr), room(r), status(s) {}
    string getTimeSlot() const { return time; }
    string getClassName() const { return className; }
    string getTrainerName() const { return trainer; }
    string getRoom() const { return room; }
    string getStatus() const { return status; }

};
