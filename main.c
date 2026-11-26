#define WIN32_LEAN_AND_MEAN

#include <winsock2.h>
#include <ws2tcpip.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <math.h>

#define DATA_FILE "student.dat"
#define TEMP_FILE "temp.dat"
#define BACKUP_FILE "student.bak"
#define SERVER_PORT 8080
#define MAX_REQUEST_SIZE 16384

struct Student {
    char rollNo[20];
    char name[50];
    char branch[20];
    int semester;
    float cgpa;
};

/* Function declarations */
void addStudent(void);
void displayStudents(void);
void searchStudent(void);
void updateStudent(void);
void deleteStudent(void);
void printStudent(struct Student s);
int findRollNo(const char rollNo[]);
void readLine(const char prompt[], char text[], int size);
int readInt(const char prompt[], int min, int max);
float readCGPA(void);
void readRollNo(char rollNo[]);
void readStudentDetails(struct Student *s);
int replaceDataFile(void);
int compareStudents(const void *a, const void *b);
void startServer(void);
void sendStudents(SOCKET client);
void handleCrud(SOCKET client, const char *method, const char *path, const char *body);
int parseStudentJson(const char *json, struct Student *s);
int saveStudents(const struct Student *items, size_t count);
int readJsonString(const char *json, const char *key, char *out, size_t cap);
int readJsonNumber(const char *json, const char *key, double *value);


/* Main Entry Point: Start Local Web Server */
int main(void)
{
    startServer();
    return 0;
}
/* Send a complete HTTP response */
void sendResponse(SOCKET client, int status,
                  const char *statusText,
                  const char *body)
{
    char header[1024];
    int bodyLength = (int)strlen(body);

    snprintf(header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: application/json; charset=utf-8\r\n"
        "Access-Control-Allow-Origin: http://localhost:5500\r\n"
        "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n",
        status, statusText, bodyLength);

    send(client, header, (int)strlen(header), 0);
    send(client, body, bodyLength, 0);
}
    /* Safely escape text for JSON */
void jsonEscape(const char *source, char *destination, size_t size)
{
    size_t j = 0;

    for (size_t i = 0; source[i] != '\0' && j + 7 < size; i++)
    {
        unsigned char ch = (unsigned char)source[i];

        if (ch == '"' || ch == '\\')
        {
            destination[j++] = '\\';
            destination[j++] = (char)ch;
        }
        else if (ch < 32)
        {
            j += (size_t)snprintf(
                destination + j, size - j, "\\u%04x", ch
            );
        }
        else
        {
            destination[j++] = (char)ch;
        }
    }

    destination[j] = '\0';
}
/* Return all student records as JSON */
void sendStudents(SOCKET client)
{
    FILE *fp;
    struct Student *students = NULL;
    struct Student s;

    size_t count = 0;
    size_t capacity = 10;

    char *response;
    size_t responseCapacity;
    size_t used = 0;

    char roll[120];
    char name[300];
    char branch[120];

    fp = fopen(DATA_FILE, "rb");

    if (fp == NULL)
    {
        sendResponse(
            client, 200, "OK",
            "{\"status\":\"success\",\"count\":0,\"students\":[]}"
        );
        return;
    }

    students = malloc(capacity * sizeof(struct Student));

    if (students == NULL)
    {
        fclose(fp);
        sendResponse(client, 500, "Internal Server Error",
                     "{\"status\":\"error\",\"message\":\"Memory allocation failed\"}");
        return;
    }

    while (fread(&s, sizeof(s), 1, fp) == 1)
    {
        if (count == capacity)
        {
            size_t newCapacity = capacity * 2;

            struct Student *temp = realloc(
                students, newCapacity * sizeof(struct Student)
            );

            if (temp == NULL)
            {
                free(students);
                fclose(fp);
                sendResponse(client, 500, "Internal Server Error",
                             "{\"status\":\"error\",\"message\":\"Memory allocation failed\"}");
                return;
            }

            students = temp;
            capacity = newCapacity;
        }

        students[count++] = s;
    }

    if (ferror(fp))
    {
        free(students);
        fclose(fp);
        sendResponse(client, 500, "Internal Server Error",
                     "{\"status\":\"error\",\"message\":\"Database read failed\"}");
        return;
    }

    fclose(fp);

    qsort(students, count, sizeof(struct Student), compareStudents);

    if (count > (SIZE_MAX - 128) / 1024)
    {
        free(students);
        sendResponse(client, 500, "Internal Server Error",
                     "{\"status\":\"error\",\"message\":\"Database too large\"}");
        return;
    }

    responseCapacity = count * 1024 + 128;
    response = malloc(responseCapacity);

    if (response == NULL)
    {
        free(students);
        sendResponse(client, 500, "Internal Server Error",
                     "{\"status\":\"error\",\"message\":\"Memory allocation failed\"}");
        return;
    }

    used += (size_t)snprintf(
        response, responseCapacity,
        "{\"status\":\"success\",\"count\":%zu,\"students\":[",
        count
    );

    for (size_t i = 0; i < count; i++)
    {
        jsonEscape(students[i].rollNo, roll, sizeof(roll));
        jsonEscape(students[i].name, name, sizeof(name));
        jsonEscape(students[i].branch, branch, sizeof(branch));

        int written = snprintf(
            response + used,
            responseCapacity - used,

            "%s{\"rollNo\":\"%s\","
            "\"name\":\"%s\","
            "\"branch\":\"%s\","
            "\"semester\":%d,"
            "\"cgpa\":%.2f}",

            i == 0 ? "" : ",",
            roll,
            name,
            branch,
            students[i].semester,
            students[i].cgpa
        );

        if (written < 0 || (size_t)written >= responseCapacity - used)
        {
            free(response);
            free(students);
            sendResponse(client, 500, "Internal Server Error",
                         "{\"status\":\"error\",\"message\":\"Response too large\"}");
            return;
        }

        used += (size_t)written;
    }

    snprintf(response + used, responseCapacity - used, "]}");

    sendResponse(client, 200, "OK", response);

    free(response);
    free(students);
}


/* Start the local HTTP server */
void startServer(void)
{
    WSADATA wsaData;
    SOCKET serverSocket;
    SOCKET clientSocket;

    struct sockaddr_in serverAddress;
    struct sockaddr_in clientAddress;

    int clientLength = sizeof(clientAddress);
    int bytesReceived;

    char request[MAX_REQUEST_SIZE + 1];

    printf("\n");
    printf("========================================\n");
    printf("       STUDENT DATABASE WEB SERVER      \n");
    printf("========================================\n");

    /* Initialize Winsock */
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        printf("Winsock initialization failed.\n");
        return;
    }

    /* Create server socket */
    serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (serverSocket == INVALID_SOCKET)
    {
        printf("Socket creation failed.\n");
        WSACleanup();
        return;
    }

    /* Configure server address */
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(SERVER_PORT);
    serverAddress.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    /* Bind socket */
    if (bind(serverSocket,
             (struct sockaddr *)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR)
    {
        printf("Port %d is unavailable.\n", SERVER_PORT);
        closesocket(serverSocket);
        WSACleanup();
        return;
    }

    /* Start listening */
    if (listen(serverSocket, 10) == SOCKET_ERROR)
    {
        printf("Server listening failed.\n");
        closesocket(serverSocket);
        WSACleanup();
        return;
    }

    printf("\nServer started successfully!\n");
    printf("Dashboard API: http://localhost:8080\n");
    printf("Health check:  http://localhost:8080/api/health\n");
    printf("\nPress CTRL+C to stop the server.\n");

    /* Accept incoming browser connections */
    while (1)
    {
        clientSocket = accept(
            serverSocket,
            (struct sockaddr *)&clientAddress,
            &clientLength
        );

        if (clientSocket == INVALID_SOCKET)
        {
            continue;
        }

        memset(request, 0, sizeof(request));
        bytesReceived = recv(clientSocket, request, MAX_REQUEST_SIZE, 0);

        if (bytesReceived > 0)
        {
            int total = bytesReceived;
            char *headerEnd;
            int contentLength = 0;
            while ((headerEnd = strstr(request, "\r\n\r\n")) == NULL && total < MAX_REQUEST_SIZE) {
                int n = recv(clientSocket, request + total, MAX_REQUEST_SIZE - total, 0);
                if (n <= 0) break;
                total += n;
                request[total] = '\0';
            }
            request[total] = '\0';
            headerEnd = strstr(request, "\r\n\r\n");
            if (headerEnd) {
                char *cl = strstr(request, "Content-Length:");
                if (cl && cl < headerEnd) contentLength = atoi(cl + 15);
                size_t headerBytes = (size_t)(headerEnd + 4 - request);
                while ((int)(total - (int)headerBytes) < contentLength && total < MAX_REQUEST_SIZE) {
                    int n = recv(clientSocket, request + total, MAX_REQUEST_SIZE - total, 0);
                    if (n <= 0) break;
                    total += n;
                    request[total] = '\0';
                }
                if ((int)(total - (int)headerBytes) < contentLength) {
                    sendResponse(clientSocket, 400, "Bad Request", "{\"status\":\"error\",\"message\":\"Incomplete request body\"}");
                    closesocket(clientSocket);
                    continue;
                }
                char method[8] = {0}, path[128] = {0};
                sscanf(request, "%7s %127s", method, path);
                char *body = headerEnd + 4;
                printf("\nRequest: %.100s\n", request);
                if (strcmp(method, "GET") == 0 && strncmp(path, "/api/health", 11) == 0)
            {
                sendResponse(
                    clientSocket,
                    200,
                    "OK",
                    "{\"status\":\"success\","
                    "\"message\":\"Student Database Server is running\","
                    "\"storage\":\"local\","
                    "\"backend\":\"C\"}"
                );
            }
                else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/students") == 0)
                {
                    sendStudents(clientSocket);
                }
                else if (strcmp(method, "POST") == 0 || strcmp(method, "PUT") == 0 || strcmp(method, "DELETE") == 0)
                {
                    handleCrud(clientSocket, method, path, body);
                }
                else if (strcmp(method, "OPTIONS") == 0)
            {
                sendResponse(
                    clientSocket,
                    200,
                    "OK",
                    "{}"
                );
            }
            else
            {
                sendResponse(
                    clientSocket,
                    404,
                    "Not Found",
                    "{\"status\":\"error\","
                    "\"message\":\"API endpoint not found\"}"
                );
            }
        }
        }

        closesocket(clientSocket);
    }

    closesocket(serverSocket);
    WSACleanup();
}

/* Read a JSON string property. Escaped quotes are rejected deliberately for simple, safe fields. */
int readJsonString(const char *json, const char *key, char *out, size_t cap)
{
    char pattern[64];
    const char *p;
    size_t n = 0;
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    p = strstr(json, pattern);
    if (!p || !(p = strchr(p + strlen(pattern), ':'))) return 0;
    p++;
    while (isspace((unsigned char)*p)) p++;
    if (*p++ != '"') return 0;
    while (*p && *p != '"') {
        if (*p == '\\' || (unsigned char)*p < 32 || n + 1 >= cap) return 0;
        out[n++] = *p++;
    }
    if (*p != '"') return 0;
    out[n] = '\0';
    return n > 0;
}

int readJsonNumber(const char *json, const char *key, double *value)
{
    char pattern[64];
    const char *p;
    char *end;
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    p = strstr(json, pattern);
    if (!p || !(p = strchr(p + strlen(pattern), ':'))) return 0;
    *value = strtod(p + 1, &end);
    return end != p + 1 && isfinite(*value);
}

int parseStudentJson(const char *json, struct Student *s)
{
    double semester, cgpa;
    memset(s, 0, sizeof(*s));
    if (!readJsonString(json, "rollNo", s->rollNo, sizeof(s->rollNo)) ||
        !readJsonString(json, "name", s->name, sizeof(s->name)) ||
        !readJsonString(json, "branch", s->branch, sizeof(s->branch)) ||
        !readJsonNumber(json, "semester", &semester) ||
        !readJsonNumber(json, "cgpa", &cgpa)) return 0;
    if (strlen(s->rollNo) >= sizeof(s->rollNo) || strlen(s->name) >= sizeof(s->name) ||
        strlen(s->branch) >= sizeof(s->branch) || semester < 1 || semester > 8 ||
        semester != (int)semester || cgpa < 0 || cgpa > 10) return 0;
    int hasLetter = 0, hasDigit = 0;
    for (size_t i = 0; s->rollNo[i]; i++) {
        unsigned char c = (unsigned char)s->rollNo[i];
        if (isalpha(c)) hasLetter = 1;
        else if (isdigit(c)) hasDigit = 1;
        else return 0;
    }
    if (!hasLetter || !hasDigit) return 0;
    s->semester = (int)semester;
    s->cgpa = (float)cgpa;
    return 1;
}

int saveStudents(const struct Student *items, size_t count)
{
    FILE *fp = fopen(TEMP_FILE, "wb");
    if (!fp) return 0;
    if (count && fwrite(items, sizeof(*items), count, fp) != count) {
        fclose(fp); remove(TEMP_FILE); return 0;
    }
    if (fclose(fp) != 0) { remove(TEMP_FILE); return 0; }
    /* Keep the existing database recoverable until the replacement is complete. */
    remove(BACKUP_FILE);
    if (rename(DATA_FILE, BACKUP_FILE) != 0 && errno != ENOENT) { remove(TEMP_FILE); return 0; }
    if (rename(TEMP_FILE, DATA_FILE) != 0) {
        rename(BACKUP_FILE, DATA_FILE); remove(TEMP_FILE); return 0;
    }
    remove(BACKUP_FILE);
    return 1;
}

void handleCrud(SOCKET client, const char *method, const char *path, const char *body)
{
    struct Student *items = NULL, incoming;
    size_t count = 0, cap = 16, index = (size_t)-1;
    FILE *fp;
    char roll[20] = {0};
    if (strcmp(method, "DELETE") == 0) {
        const char *q = strchr(path, '?');
        if (!q || strncmp(q + 1, "rollNo=", 7) != 0 || strlen(q + 8) >= sizeof(roll)) {
            sendResponse(client, 400, "Bad Request", "{\"status\":\"error\",\"message\":\"rollNo query parameter is required\"}"); return;
        }
        strcpy(roll, q + 8);
        char *amp = strchr(roll, '&'); if (amp) *amp = '\0';
        for (size_t i = 0; roll[i]; i++) if (!isalnum((unsigned char)roll[i])) {
            sendResponse(client, 400, "Bad Request", "{\"status\":\"error\",\"message\":\"Invalid roll number\"}"); return;
        }
    } else {
        if (!parseStudentJson(body, &incoming)) {
            sendResponse(client, 400, "Bad Request", "{\"status\":\"error\",\"message\":\"Invalid student data. Check required fields and ranges.\"}"); return;
        }
        strcpy(roll, incoming.rollNo);
    }
    fp = fopen(DATA_FILE, "rb");
    if (fp) {
        struct Student item;
        items = malloc(cap * sizeof(*items));
        if (!items) { fclose(fp); sendResponse(client, 500, "Internal Server Error", "{\"status\":\"error\",\"message\":\"Out of memory\"}"); return; }
        while (fread(&item, sizeof(item), 1, fp) == 1) {
            if (count == cap) { cap *= 2; struct Student *tmp = realloc(items, cap * sizeof(*items)); if (!tmp) { free(items); fclose(fp); sendResponse(client, 500, "Internal Server Error", "{\"status\":\"error\",\"message\":\"Out of memory\"}"); return; } items = tmp; }
            items[count] = item;
            if (strcmp(item.rollNo, roll) == 0) index = count;
            count++;
        }
        fclose(fp);
    } else {
        items = malloc(cap * sizeof(*items));
        if (!items) { sendResponse(client, 500, "Internal Server Error", "{\"status\":\"error\",\"message\":\"Out of memory\"}"); return; }
    }
    if (strcmp(method, "POST") == 0) {
        if (index != (size_t)-1) { free(items); sendResponse(client, 409, "Conflict", "{\"status\":\"error\",\"message\":\"Roll number already exists\"}"); return; }
        if (count == cap) { struct Student *tmp = realloc(items, (cap + 1) * sizeof(*items)); if (!tmp) { free(items); sendResponse(client, 500, "Internal Server Error", "{\"status\":\"error\",\"message\":\"Out of memory\"}"); return; } items = tmp; }
        items[count++] = incoming;
    } else if (strcmp(method, "PUT") == 0) {
        if (index == (size_t)-1) { free(items); sendResponse(client, 404, "Not Found", "{\"status\":\"error\",\"message\":\"Student not found\"}"); return; }
        items[index] = incoming;
    } else {
        if (index == (size_t)-1) { free(items); sendResponse(client, 404, "Not Found", "{\"status\":\"error\",\"message\":\"Student not found\"}"); return; }
        for (size_t i = index; i + 1 < count; i++) items[i] = items[i + 1];
        count--;
    }
    if (!saveStudents(items, count)) { free(items); sendResponse(client, 500, "Internal Server Error", "{\"status\":\"error\",\"message\":\"Could not save student.dat\"}"); return; }
    free(items);
    sendResponse(client, 200, "OK", "{\"status\":\"success\",\"message\":\"Student record saved successfully\"}");
}

/* Comparison function for qsort */
int compareStudents(const void *a, const void *b)
{
    struct Student *studentA = (struct Student *)a;
    struct Student *studentB = (struct Student *)b;
    return strcmp(studentA->rollNo, studentB->rollNo);
}

/* Read a line safely, including names with spaces */
void readLine(const char prompt[], char text[], int size)
{
    int ch;
    size_t len;

    while (1) {
        printf("%s", prompt);

        if (fgets(text, size, stdin) == NULL) {
            printf("\nInput ended. Please restart the program.\n");
            exit(EXIT_FAILURE);
        }

        len = strlen(text);

        if (len > 0 && text[len - 1] == '\n') {
            text[len - 1] = '\0';
        } else {
            ch = getchar();

            if (ch != '\n' && ch != EOF) {
                while (ch != '\n' && ch != EOF) {
                    ch = getchar();
                }

                printf("Input is too long. Try again.\n");
                continue;
            }
        }

        if (strlen(text) == 0) {
            printf("Input cannot be empty. Try again.\n");
            continue;
        }

        return;
    }
}

/* Read an integer within a given range */
int readInt(const char prompt[], int min, int max)
{
    char text[100];
    char *end;
    long value;

    while (1) {
        readLine(prompt, text, sizeof(text));

        value = strtol(text, &end, 10);

        while (isspace((unsigned char)*end)) {
            end++;
        }

        if (*end == '\0' && end != text &&
            value >= min && value <= max) {
            return (int)value;
        }

        printf("Enter a valid value from %d to %d.\n", min, max);
    }
}

/* Read and validate an alphanumeric roll number */
void readRollNo(char rollNo[])
{
    char text[100];
    int i, hasLetter, hasDigit, valid;

    while (1) {
        readLine("Enter roll number (e.g. BTMC26O1045): ",
                 text, sizeof(text));

        if (strlen(text) >= sizeof(((struct Student *)0)->rollNo)) {
            printf("Roll number must be at most 19 characters.\n");
            continue;
        }

        hasLetter = 0;
        hasDigit = 0;
        valid = 1;

        for (i = 0; text[i] != '\0'; i++) {
            unsigned char ch = (unsigned char)text[i];

            if (isalpha(ch)) {
                hasLetter = 1;
            } else if (isdigit(ch)) {
                hasDigit = 1;
            } else {
                valid = 0;
                break;
            }
        }

        if (valid && hasLetter && hasDigit) {
            strcpy(rollNo, text);
            return;
        }

        printf("Use only letters and digits, with at least one of each.\n");
    }
}

/* Read CGPA between 0.0 and 10.0 */
float readCGPA(void)
{
    char text[100];
    char *end;
    float value;

    while (1) {
        readLine("Enter CGPA (0.0 to 10.0): ",
                 text, sizeof(text));

        value = strtof(text, &end);

        while (isspace((unsigned char)*end)) {
            end++;
        }

        if (end != text && *end == '\0' &&
            value >= 0.0f && value <= 10.0f) {
            return value;
        }

        printf("Invalid CGPA. Enter a value from 0.0 to 10.0.\n");
    }
}

/* Read the details that can be added or updated */
void readStudentDetails(struct Student *s)
{
    readLine("Enter student name: ", s->name, sizeof(s->name));
    readLine("Enter branch: ", s->branch, sizeof(s->branch));
    s->semester = readInt("Enter semester (1-8): ", 1, 8);
    s->cgpa = readCGPA();
}

/* Check whether a roll number already exists */
int findRollNo(const char rollNo[])
{
    FILE *fp;
    struct Student s;

    fp = fopen(DATA_FILE, "rb");
    if (fp == NULL) {
        return 0;
    }

    while (fread(&s, sizeof(s), 1, fp) == 1) {
        if (strcmp(s.rollNo, rollNo) == 0) {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* Display one student */
void printStudent(struct Student s)
{
    printf("%-19s %-24s %-12s %-10d %.2f\n",
           s.rollNo, s.name, s.branch, s.semester, s.cgpa);
}

/* Add a new student */
void addStudent(void)
{
    FILE *fp;
    struct Student s;

    printf("\n--- ADD STUDENT ---\n");

    readRollNo(s.rollNo);

    if (findRollNo(s.rollNo)) {
        printf("This roll number already exists.\n");
        return;
    }

    readStudentDetails(&s);

    fp = fopen(DATA_FILE, "ab");

    if (fp == NULL) {
        printf("Error: Could not open the database file.\n");
        return;
    }

    if (fwrite(&s, sizeof(s), 1, fp) == 1) {
        if (fclose(fp) == 0) {
            printf("Student added successfully.\n");
        } else {
            printf("Error while closing the database file.\n");
        }
    } else {
        printf("Error while saving the student record.\n");
        fclose(fp);
    }
}

/* Display all students - Automatically sorted via qsort */
void displayStudents(void)
{
    FILE *fp;
    struct Student *studentArray = NULL;
    struct Student s;
    int count = 0;
    int capacity = 10;

    printf("\n--- ALL STUDENTS (SORTED BY ROLL NUMBER) ---\n");

    fp = fopen(DATA_FILE, "rb");
    if (fp == NULL) {
        printf("No database file found. Add a student first.\n");
        return;
    }

    studentArray = malloc(capacity * sizeof(struct Student));
    if (studentArray == NULL) {
        printf("Memory allocation failed.\n");
        fclose(fp);
        return;
    }

    while (fread(&s, sizeof(s), 1, fp) == 1) {
        if (count >= capacity) {
            capacity *= 2;
            struct Student *temp = realloc(studentArray, capacity * sizeof(struct Student));
            if (temp == NULL) {
                printf("Memory reallocation failed.\n");
                free(studentArray);
                fclose(fp);
                return;
            }
            studentArray = temp;
        }
        studentArray[count] = s;
        count++;
    }

    if (ferror(fp)) {
        printf("Error while reading the database.\n");
        free(studentArray);
        fclose(fp);
        return;
    }

    if (count == 0) {
        printf("No student records found.\n");
    } else {
        qsort(studentArray, count, sizeof(struct Student), compareStudents);

        printf("%-19s %-24s %-12s %-10s %s\n",
               "Roll Number", "Name", "Branch", "Semester", "CGPA");
        printf("--------------------------------------------------------------------------\n");

        for (int i = 0; i < count; i++) {
            printStudent(studentArray[i]);
        }
        printf("\nTotal students: %d\n", count);
    }

    free(studentArray);
    fclose(fp);
}

/* Search for a student */
void searchStudent(void)
{
    FILE *fp;
    struct Student s;
    char rollNo[20];
    int found = 0;

    printf("\n--- SEARCH STUDENT ---\n");
    readRollNo(rollNo);

    fp = fopen(DATA_FILE, "rb");

    if (fp == NULL) {
        printf("No database file found.\n");
        return;
    }

    while (fread(&s, sizeof(s), 1, fp) == 1) {
        if (strcmp(s.rollNo, rollNo) == 0) {
            printf("\nStudent found:\n");
            printf("%-19s %-24s %-12s %-10s %s\n",
                   "Roll Number", "Name", "Branch", "Semester", "CGPA");
            printStudent(s);
            found = 1;
            break;
        }
    }

    if (ferror(fp)) {
        printf("Error while reading the database.\n");
    } else if (!found) {
        printf("Student not found.\n");
    }

    fclose(fp);
}

/* Update a student's details */
void updateStudent(void)
{
    FILE *fp;
    struct Student s;
    char rollNo[20];

    printf("\n--- UPDATE STUDENT ---\n");
    readRollNo(rollNo);

    fp = fopen(DATA_FILE, "r+b");
    if (fp == NULL) {
        printf("Could not open the database. Add a student first.\n");
        return;
    }

    while (1) {
        long recordPosition = ftell(fp);

        if (recordPosition < 0) {
            printf("Error locating the current record.\n");
            fclose(fp);
            return;
        }

        if (fread(&s, sizeof(s), 1, fp) != 1) {
            if (ferror(fp)) {
                printf("Error while reading the database.\n");
                fclose(fp);
                return;
            }
            break;
        }

        if (strcmp(s.rollNo, rollNo) == 0) {
            printf("Enter the new details. Roll number will remain unchanged.\n");
            readStudentDetails(&s);

            if (fseek(fp, recordPosition, SEEK_SET) != 0) {
                printf("Error locating the record for updating.\n");
                fclose(fp);
                return;
            }

            if (fwrite(&s, sizeof(s), 1, fp) != 1) {
                printf("Error while saving the updated record.\n");
                fclose(fp);
                return;
            }

            if (fclose(fp) != 0) {
                printf("Error while closing the database file.\n");
                return;
            }

            printf("Student updated successfully.\n");
            return;
        }
    }

    fclose(fp);
    printf("Student with roll number %s not found.\n", rollNo);
}

/* Delete a student record using a temporary file */
void deleteStudent(void)
{
    FILE *fpSrc, *fpDst;
    struct Student s;
    char rollNo[20];
    int found = 0;
    int readError = 0;
    int writeError = 0;
    int closeSrcError;
    int closeDstError;

    printf("\n--- DELETE STUDENT ---\n");
    readRollNo(rollNo);

    fpSrc = fopen(DATA_FILE, "rb");
    if (fpSrc == NULL) {
        printf("No database file found.\n");
        return;
    }

    fpDst = fopen(TEMP_FILE, "wb");
    if (fpDst == NULL) {
        printf("Error creating temporary file.\n");
        fclose(fpSrc);
        return;
    }

    while (fread(&s, sizeof(s), 1, fpSrc) == 1) {
        if (strcmp(s.rollNo, rollNo) == 0) {
            found = 1;
            continue;
        }

        if (fwrite(&s, sizeof(s), 1, fpDst) != 1) {
            writeError = 1;
            break;
        }
    }

    if (ferror(fpSrc)) {
        readError = 1;
    }

    closeSrcError = fclose(fpSrc);
    closeDstError = fclose(fpDst);

    if (readError || writeError || closeSrcError != 0 || closeDstError != 0) {
        printf("Error preparing the updated database. Original data was kept.\n");
        remove(TEMP_FILE);
        return;
    }

    if (!found) {
        if (remove(TEMP_FILE) != 0) {
            printf("Student not found. Warning: temporary file could not be removed.\n");
        } else {
            printf("Student with roll number %s not found.\n", rollNo);
        }
        return;
    }

    if (replaceDataFile() == 0) {
        printf("Student deleted successfully.\n");
    } else {
        printf("Deletion failed. Check the database and backup files.\n");
    }
}

/* Replace the database while keeping a backup for recovery */
int replaceDataFile(void)
{
    if (remove(BACKUP_FILE) != 0 && errno != ENOENT) {
        printf("Error: Could not remove the previous backup file.\n");
        remove(TEMP_FILE);
        return -1;
    }

    if (rename(DATA_FILE, BACKUP_FILE) != 0) {
        printf("Error: Could not create a backup of the database.\n");
        remove(TEMP_FILE);
        return -1;
    }

    if (rename(TEMP_FILE, DATA_FILE) != 0) {
        printf("Error: Could not activate the updated database. Restoring backup...\n");
        if (rename(BACKUP_FILE, DATA_FILE) != 0) {
            printf("Critical error: Automatic restoration failed. Keep student.bak safe.\n");
        }
        return -1;
    }

    if (remove(BACKUP_FILE) != 0) {
        printf("Warning: Student was deleted, but student.bak could not be removed.\n");
    }

    return 0;
}
