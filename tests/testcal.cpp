#include <iostream>
#include <cstdlib>

using namespace std;

void callocTest() {

    cout << "[Calloc Test]" << endl;

    int* arr = (int*)calloc(256, sizeof(int));

    if (arr) {

        arr[0] = 100;
    }

    free(arr);
}

int main() {

    callocTest();

    return 0;
}
