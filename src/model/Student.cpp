#include "model/Student.hpp"

namespace sis {

std::string Student::fullName() const {
    if (name.empty()) {
        return surname;
    }
    if (surname.empty()) {
        return name;
    }
    return name + " " + surname;
}

}  // namespace sis
