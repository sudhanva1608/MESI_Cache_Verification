#ifndef REFERENCE_MODEL_H
#define REFERENCE_MODEL_H

#include <map>

class ReferenceModel {
private:
    std::map<int, int> expectedMemory;
public:
    explicit ReferenceModel(int initialMemoryValue = 0);
    void write(int address, int value);
    int read(int address) const;
};

#endif