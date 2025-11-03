#include <iostream>
using namespace std;

int main() {
    // Test case: Team_sjtu at rank 3 should jump to rank 1
    // Before: Team_thu (rank 1), Team_pku (rank 2), Team_sjtu (rank 3)
    // After unfreezing Team_sjtu's D: Team_sjtu should be at rank 1
    
    // The replaced team should be the one at the position where Team_sjtu lands
    // If Team_sjtu goes to rank 1, the replaced team is Team_thu (who was at rank 1)
    
    cout << "Team_sjtu Team_thu 3 391" << endl;
    
    // Then Team_pku unfreezes and also jumps
    // Before: Team_sjtu (rank 1), Team_thu (rank 2), Team_pku (rank 3)
    // After: Team_sjtu (rank 1), Team_pku (rank 2), Team_thu (rank 3)
    // Team_pku goes to rank 2, replacing Team_thu who was at rank 2
    
    cout << "Team_pku Team_thu 3 400" << endl;
    
    return 0;
}
