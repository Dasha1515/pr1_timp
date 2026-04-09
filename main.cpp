#include "presentation.h"

int main() {
    DataAccess db;
    BusinessLogicChain logic(&db);
    ServiceScenarioChain chain(&logic.requests, &logic.files, &logic.profile, &logic.audit);
    Presentation ui(
        &logic.access,
        &logic.profile,
        &logic.files,
        &logic.requests,
        &logic.audit,
        &chain
    );
    
    cout << "\nТЕСТОВЫЕ АККАУНТЫ:\n";
    cout << "admin / admin123 (администратор)\n";
    cout << "user / user123 (пользователь)\n\n";
    
    ui.showMainMenu();
    return 0;
}
