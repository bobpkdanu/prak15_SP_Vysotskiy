#include <iostream>
#include <windows.h>
#include <fstream>


using namespace std;

struct BankAccount
{
    int accountNumber;
    int balance;
};

bool CreateAccount(HANDLE hMutex)
{
    DWORD result = WaitForSingleObject(hMutex, 3000);

    if (result != WAIT_OBJECT_0 && result != WAIT_ABANDONED)
    {
        cout << "Не удалось получить мьютекс" << endl;
        return false;
    }

    ifstream check("account.bin", ios::binary);

    if (!check)
    {
        BankAccount account;

        account.accountNumber = 10001;
        account.balance = 10000;

        ofstream file("account.bin", ios::binary);

        if (!file)
        {
            cout << "Ошибка создания файла" << endl;
            ReleaseMutex(hMutex);
            return false;
        }

        file.write((char*)&account, sizeof(account));
        file.close();

        cout << "Банковский счёт создан" << endl;
    }

    check.close();

    ReleaseMutex(hMutex);

    return true;
}

void Operation(HANDLE hMutex, int sum, int action)
{
    DWORD result = WaitForSingleObject(hMutex, 3000);

    if (result == WAIT_TIMEOUT)
    {
        cout << "Время ожидания истекло" << endl;
        return;
    }

    if (result == WAIT_FAILED)
    {
        cout << "Ошибка ожидания" << endl;
        return;
    }

    if (result == WAIT_ABANDONED)
    {
        cout << "Предыдущий процесс не освободил" << endl;
    }

    BankAccount account;

    fstream file("account.bin", ios::in | ios::out | ios::binary);

    if (!file)
    {
        cout << "Ошибка открытия файла" << endl;
        ReleaseMutex(hMutex);
        return;
    }

    file.read((char*)&account, sizeof(account));

    if (!file || account.accountNumber != 10001 || account.balance < 0)
    {
        cout << "Некорректные данные счёта" << endl;
        file.close();
        ReleaseMutex(hMutex);
        return;
    }

    int startBalance = account.balance;
    bool success = false;

    if (action == 0)
    {
        success = true;
    }

    else if (action == 1)
    {
        if (sum > 0 && account.balance <= INT_MAX - sum)
        {
            account.balance += sum;
            success = true;
        }
    }

    else if (action == 2)
    {
        if (sum > 0 && account.balance >= sum)
        {
            account.balance -= sum;
            success = true;
        }
    }

    if (success && action != 0)
    {
        file.seekp(0);

        file.write((char*)&account, sizeof(account));
        file.flush();

        if (!file)
        {
            cout << "Ошибка записи файла" << endl;
            success = false;
        }
    }

    file.close();

    cout << "PID: " << GetCurrentProcessId() << endl;

    if (action == 0) cout << "Текущий баланс: " << account.balance << endl;

    else cout << "Сумма операции: " << sum << endl;

    cout << "Конечный баланс: " << account.balance << endl;

    if (success) cout << "Операция выполнена" << endl;

    else cout << "Операция отменена" << endl;

    if (action != 0)
    {
        ofstream log("operations.log", ios::app);

        if (log)
        {
            log << GetCurrentProcessId() << " | " << startBalance << " | " << (action == 1 ? "Пополнение" : "Снятие") 
                << " | "  << sum << " | " << account.balance << " | " << (success ? "Успешно" : "Отказ") << endl;

            log.close();
        }
    }

    ReleaseMutex(hMutex);
}

int main()
{
    setlocale(LC_ALL, "Russian");

    srand(time(NULL));

    HANDLE hMutex = CreateMutex(NULL, FALSE, L"Local\\VysotskiyMutex");

    if (hMutex == NULL)
    {
        cout << "Ошибка создания мьютекса" << endl;
        return 1;
    }

    if (!CreateAccount(hMutex))
    {
        CloseHandle(hMutex);
        return 1;
    }

    int choice;
    int sum;

    do
    {
        cout << "1. Просмотр баланса" << endl;
        cout << "2. Пополнение счёта" << endl;
        cout << "3. Снятие денег" << endl;
        cout << "4. Автоматические операции" << endl;
        cout << "0. Выход" << endl;

        cout << "Выберите действие: ";
        cin >> choice;

        if (choice == 1)
        {
            Operation(hMutex, 0, 0);
        }

        else if (choice == 2)
        {
            cout << "Введите сумму: ";
            cin >> sum;

            Operation(hMutex, sum, 1);
        }

        else if (choice == 3)
        {
            cout << "Введите сумму: ";
            cin >> sum;

            Operation(hMutex, sum, 2);
        }

        else if (choice == 4)
        {
            cout << "Начало автоматических операций" << endl;

            for (int i = 0; i < 20; i++)
            {
                int sum = 100 + rand() % 901;
                int action = 1 + rand() % 2;

                cout << "Операция " << i + 1 << endl;

                Operation(hMutex, sum, action);

                if (i < 19)
                {
                    Sleep(100 + rand() % 401);
                }
            }

            cout << "Автоматические операции завершены" << endl;
        }

    } while (choice != 0);

    CloseHandle(hMutex);

    cout << "Пока пока" << endl;

    return 0;
}