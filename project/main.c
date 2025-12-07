#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define USERS_FILE "users.txt"
#define STUDENTS_FILE "students.txt"
#define TEMP_FILE "temp.txt"

typedef struct {
    char username[50];
    char password[200];
} User;

typedef struct {
    char username[50];
    char regno[20];
    char name[50];
    char dept[50];
    float cgpa;
} Student;

char currentUser[50] = {0};

const unsigned char XOR_KEY = 0x5A;

void bytes_to_hex(const unsigned char *in, int in_len, char *out) {
    static const char hex[] = "0123456789ABCDEF";
    int j = 0;
    for (int i = 0; i < in_len; ++i) {
        unsigned char b = in[i];
        out[j++] = hex[b >> 4];
        out[j++] = hex[b & 0xF];
    }
    out[j] = '\0';
}

int hex_to_bytes(const char *hex, unsigned char *out, int max_out_len) {
    int len = strlen(hex);
    if (len % 2 != 0) return -1;
    int bytes = len / 2;
    if (bytes > max_out_len) return -1;
    for (int i = 0; i < bytes; ++i) {
        char a = hex[2*i];
        char b = hex[2*i + 1];
        if (!isxdigit((unsigned char)a) || !isxdigit((unsigned char)b)) return -1;
        unsigned char high = (unsigned char)(isdigit((unsigned char)a) ? a - '0' : (toupper(a) - 'A' + 10));
        unsigned char low  = (unsigned char)(isdigit((unsigned char)b) ? b - '0' : (toupper(b) - 'A' + 10));
        out[i] = (high << 4) | low;
    }
    return bytes;
}

void encrypt_password_to_hex(const char *plain, char *out_hex) {
    int len = strlen(plain);
    unsigned char buf[512];
    for (int i = 0; i < len; ++i) {
        buf[i] = ((unsigned char)plain[i]) ^ XOR_KEY;
    }
    bytes_to_hex(buf, len, out_hex);
}

int decrypt_hex_to_password(const char *hex, char *out_plain, int max_out_len) {
    unsigned char buf[512];
    int bytes = hex_to_bytes(hex, buf, sizeof(buf));
    if (bytes < 0 || bytes + 1 > max_out_len) return 0;
    for (int i = 0; i < bytes; ++i) {
        out_plain[i] = (char)(buf[i] ^ XOR_KEY);
    }
    out_plain[bytes] = '\0';
    return 1;
}

int login();
int registerUser();
void mainMenu();
void addStudent();
void displayStudents();
void searchByName();
void searchByRegNo();
void updateStudent();
void deleteStudent();

int main() {
    int choice;
    printf("=== Welcome to SRMS ===\n");
    printf("1. Login\n2. Register\nChoose: ");
    if (scanf("%d", &choice) != 1) return 0;
    getchar();

    if (choice == 1) {
        if (!login()) return 0;
    } else if (choice == 2) {
        if (!registerUser()) return 0;
        if (!login()) return 0;
    } else return 0;

    printf("\n? Logged in as: %s\n", currentUser);
    mainMenu();
    return 0;
}

int registerUser() {
    User u, temp;
    char plain[100];
    FILE *fp = fopen(USERS_FILE, "a+");
    if (!fp) return 0;

    printf("Enter new username: ");
    if (scanf("%49s", u.username) != 1) { fclose(fp); return 0; }
    getchar();

    rewind(fp);
    while (fscanf(fp, "%49s %199s", temp.username, temp.password) == 2) {
        if (strcmp(temp.username, u.username) == 0) {
            fclose(fp);
            return 0;
        }
    }

    printf("Enter new password: ");
    if (fgets(plain, sizeof(plain), stdin) == NULL) { fclose(fp); return 0; }
    plain[strcspn(plain, "\n")] = '\0';

    encrypt_password_to_hex(plain, u.password);
    fprintf(fp, "%s %s\n", u.username, u.password);
    fclose(fp);
    return 1;
}

int login() {
    User u;
    FILE *fp = fopen(USERS_FILE, "r");
    if (!fp) return 0;

    char uname[50], pass[100];
    printf("Username: ");
    if (scanf("%49s", uname) != 1) { fclose(fp); return 0; }
    getchar();
    printf("Password: ");
    if (fgets(pass, sizeof(pass), stdin) == NULL) { fclose(fp); return 0; }
    pass[strcspn(pass, "\n")] = '\0';

    while (fscanf(fp, "%49s %199s", u.username, u.password) == 2) {
        char stored[200];
        if (!decrypt_hex_to_password(u.password, stored, sizeof(stored))) continue;
        if (strcmp(u.username, uname) == 0 && strcmp(stored, pass) == 0) {
            strcpy(currentUser, uname);
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

void mainMenu() {
    int choice;
    while (1) {
        printf("\n=== SRMS Menu ===\n");
        printf("1. Add Student\n2. Display My Students\n3. Search Student by Name\n4. Search Student by Reg No\n5. Logout\n6. Update Student\n7. Delete Student\nEnter choice: ");
        if (scanf("%d", &choice) != 1) {
            int c; while ((c = getchar()) != '\n' && c != EOF);
            continue;
        }
        getchar();

        switch (choice) {
            case 1: addStudent(); break;
            case 2: displayStudents(); break;
            case 3: searchByName(); break;
            case 4: searchByRegNo(); break;
            case 5: return;
            case 6: updateStudent(); break;
            case 7: deleteStudent(); break;
            default: break;
        }
    }
}

void addStudent() {
    Student s;
    FILE *fp = fopen(STUDENTS_FILE, "a");
    if (!fp) return;

    strncpy(s.username, currentUser, sizeof(s.username)-1);

    printf("Enter Registration Number: ");
    if (fgets(s.regno, sizeof(s.regno), stdin) == NULL) { fclose(fp); return; }
    s.regno[strcspn(s.regno, "\n")] = '\0';

    printf("Enter Name: ");
    if (fgets(s.name, sizeof(s.name), stdin) == NULL) { fclose(fp); return; }
    s.name[strcspn(s.name, "\n")] = '\0';

    printf("Enter Department: ");
    if (fgets(s.dept, sizeof(s.dept), stdin) == NULL) { fclose(fp); return; }
    s.dept[strcspn(s.dept, "\n")] = '\0';

    printf("Enter CGPA: ");
    if (scanf("%f", &s.cgpa) != 1) { fclose(fp); return; }
    getchar();

    fprintf(fp, "%s|%s|%s|%s|%.2f\n", s.username, s.regno, s.name, s.dept, s.cgpa);
    fclose(fp);
}

void displayStudents() {
    FILE *fp = fopen(STUDENTS_FILE, "r");
    if (!fp) return;

    Student s;
    char line[512], cgpa_str[32];
    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%49[^|]|%19[^|]|%49[^|]|%49[^|]|%31s",
                   s.username, s.regno, s.name, s.dept, cgpa_str) < 5)
            continue;

        s.cgpa = atof(cgpa_str);

        if (strcmp(s.username, currentUser) == 0) {
            printf("Reg No: %s | Name: %s | Dept: %s | CGPA: %.2f\n",
                   s.regno, s.name, s.dept, s.cgpa);
            found = 1;
        }
    }

    if (!found) printf("No students.\n");
    fclose(fp);
}

void searchByName() {
    FILE *fp = fopen(STUDENTS_FILE, "r");
    if (!fp) return;

    char search[50];
    printf("Enter Name to search: ");
    if (fgets(search, sizeof(search), stdin) == NULL) { fclose(fp); return; }
    search[strcspn(search, "\n")] = '\0';

    Student s;
    char line[512], cgpa_str[32];
    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%49[^|]|%19[^|]|%49[^|]|%49[^|]|%31s",
                   s.username, s.regno, s.name, s.dept, cgpa_str) < 5)
            continue;

        s.cgpa = atof(cgpa_str);

        if (strcmp(s.username, currentUser) == 0 &&
            strcasecmp(s.name, search) == 0) {
            printf("Reg No: %s | Name: %s | Dept: %s | CGPA: %.2f\n",
                   s.regno, s.name, s.dept, s.cgpa);
            found = 1;
        }
    }

    if (!found) printf("No student found.\n");
    fclose(fp);
}

void searchByRegNo() {
    FILE *fp = fopen(STUDENTS_FILE, "r");
    if (!fp) return;

    char search[20];
    printf("Enter Reg No to search: ");
    if (fgets(search, sizeof(search), stdin) == NULL) { fclose(fp); return; }
    search[strcspn(search, "\n")] = '\0';

    Student s;
    char line[512], cgpa_str[32];
    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%49[^|]|%19[^|]|%49[^|]|%49[^|]|%31s",
                   s.username, s.regno, s.name, s.dept, cgpa_str) < 5)
            continue;

        s.cgpa = atof(cgpa_str);

        if (strcmp(s.username, currentUser) == 0 &&
            strcmp(s.regno, search) == 0) {
            printf("Reg No: %s | Name: %s | Dept: %s | CGPA: %.2f\n",
                   s.regno, s.name, s.dept, s.cgpa);
            found = 1;
            break;
        }
    }

    if (!found) printf("No student found.\n");
    fclose(fp);
}

void updateStudent() {
    FILE *fp = fopen(STUDENTS_FILE, "r");
    FILE *temp = fopen(TEMP_FILE, "w");
    if (!fp || !temp) return;

    char reg[20];
    printf("Enter Reg No to update: ");
    if (fgets(reg, sizeof(reg), stdin) == NULL) { fclose(fp); fclose(temp); return; }
    reg[strcspn(reg, "\n")] = '\0';

    Student s;
    char line[512], cgpa_str[32];
    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%49[^|]|%19[^|]|%49[^|]|%49[^|]|%31s",
                   s.username, s.regno, s.name, s.dept, cgpa_str) < 5) {
            fputs(line, temp);
            continue;
        }

        s.cgpa = atof(cgpa_str);

        if (strcmp(s.username, currentUser) == 0 &&
            strcmp(s.regno, reg) == 0) {
            found = 1;

            char buf[128];

            printf("New Name (blank=keep): ");
            if (fgets(buf, sizeof(buf), stdin)) {
                buf[strcspn(buf, "\n")] = '\0';
                if (strlen(buf) > 0) strcpy(s.name, buf);
            }

            printf("New Dept (blank=keep): ");
            if (fgets(buf, sizeof(buf), stdin)) {
                buf[strcspn(buf, "\n")] = '\0';
                if (strlen(buf) > 0) strcpy(s.dept, buf);
            }

            printf("New CGPA (blank=keep): ");
            if (fgets(buf, sizeof(buf), stdin)) {
                buf[strcspn(buf, "\n")] = '\0';
                if (strlen(buf) > 0) s.cgpa = atof(buf);
            }

            fprintf(temp, "%s|%s|%s|%s|%.2f\n",
                    s.username, s.regno, s.name, s.dept, s.cgpa);
        } else {
            fprintf(temp, "%s|%s|%s|%s|%.2f\n",
                    s.username, s.regno, s.name, s.dept, s.cgpa);
        }
    }

    fclose(fp);
    fclose(temp);
    remove(STUDENTS_FILE);
    rename(TEMP_FILE, STUDENTS_FILE);

    if (!found) printf("No student found.\n");
}

void deleteStudent() {
    FILE *fp = fopen(STUDENTS_FILE, "r");
    FILE *temp = fopen(TEMP_FILE, "w");
    if (!fp || !temp) return;

    char reg[20];
    printf("Enter Reg No to delete: ");
    if (fgets(reg, sizeof(reg), stdin) == NULL) { fclose(fp); fclose(temp); return; }
    reg[strcspn(reg, "\n")] = '\0';

    Student s;
    char line[512], cgpa_str[32];
    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%49[^|]|%19[^|]|%49[^|]|%49[^|]|%31s",
                   s.username, s.regno, s.name, s.dept, cgpa_str) < 5) {
            fputs(line, temp);
            continue;
        }

        s.cgpa = atof(cgpa_str);

        if (strcmp(s.username, currentUser) == 0 &&
            strcmp(s.regno, reg) == 0) {
            found = 1;
            continue;
        }

        fprintf(temp, "%s|%s|%s|%s|%.2f\n",
                s.username, s.regno, s.name, s.dept, s.cgpa);
    }

    fclose(fp);
    fclose(temp);
    remove(STUDENTS_FILE);
    rename(TEMP_FILE, STUDENTS_FILE);

    if (!found) printf("No student found.\n");
}
