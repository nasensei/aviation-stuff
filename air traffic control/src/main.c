#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

//define constants and struct
#define INITIAL_CAPACITY 100 // Initial capacity of the aircrafts array
#define MAX_RADIUS 350.00 // Maximum operating radius in km
#define MIN_SEPARATION_DISTANCE 100.0 // Minimum separation distance in km
#define MIN_ALTITUDE_DIFFERENCE 750.0 // Minimum altitude difference in meters
#define INDEX_REQUEST 12 // The position of a command in an input line

typedef struct {
        int ID;
        double hour;
        double minutes;
        double north; //km
        double east; //km
        int altitude; //km
        double heading; //in radians
        double speed; //in km/h
} ADSB;

typedef struct {
    ADSB* data; // Pointer to the ADSB array
    size_t size; // num of elements currently in the array
    size_t capacity; // Total capacity of the array
} AircraftArray;

//Function prototypes
int processADSB(char *input, AircraftArray *aircrafts);
int processRequest(char *input, AircraftArray *aircrafts, int num_aircraft, int num_command);


int main(void) {
    AircraftArray aircrafts;
    aircrafts.data = malloc(INITIAL_CAPACITY * sizeof(ADSB)); // Initialize with initial capacity
    aircrafts.size = 0; // No elements initially
    aircrafts.capacity = INITIAL_CAPACITY;

    char input[1000];
	int num_aircraft = 0;
    int num_command = 0;
    while (fgets(input, 1000, stdin) != NULL){
        if (input[0] == '#'){
            if (processADSB(input, &aircrafts) == 1){
                num_command++;
                num_aircraft++;
				continue;
            }
        }
        else if (input[0] == '*'){
            if (processRequest(input, &aircrafts, num_aircraft, num_command) == 1){
                num_command = 0;
                continue;
            }
            else {
                return 0;
            }
        }
    } 
    free(aircrafts.data);
    return 0;
}

// Function to add an ADSB struct to the AircraftArray
void addADSB(AircraftArray* aircrafts, const ADSB* data) {
    // Check if the array needs to be resized
    if (aircrafts->size == aircrafts->capacity) {
        aircrafts->capacity *= 2; // Double the capacity
        aircrafts->data = realloc(aircrafts->data, aircrafts->capacity * sizeof(ADSB));
    }

    // Copy the data into the array
    aircrafts->data[aircrafts->size] = *data;
    aircrafts->size++;
}

int processADSB(char *input, AircraftArray *aircrafts) {
    char *token;
    ADSB newAircraft;
    const char comma[2] = ",";
    const char colon[2] = ":";
    int input_size = strlen(input);
    for (int i = 0; i < input_size; i++){
        if (input[i] == '\n'){
            input[i] = '\0';
        }
    }
    char *input_copy = strdup(input);
    if (input_copy == NULL) {
        // Handle memory allocation error
        return 0;
    }
	char *start_position = strdup(input);
	if (start_position == NULL) {
        // Handle memory allocation error
        return 0;
	}
    // Split the input string by comma
    token = strtok(input, comma);
    // Iterate through the tokens
    while (token != NULL) {
        int token_len = strlen(token);
        for (int i = 0; i <= token_len; i++){
            if (token[i] == '\0'){
                token[i] = ',';
                token[i+1] = '\0';
            }
        }
        int before_len = strlen(start_position);
        int chopped_len = strlen(token);
        for (int i = 0; i < before_len; i++){
            int temp = i;
            for (int j = 0; j < chopped_len; j++){
                if (start_position[i]==token[j]){
                    i++;
                }
            }
            int count = i - temp;
            if (count == chopped_len){
                int j;
                for(j = temp; j < before_len - chopped_len; j++){
                    start_position[j] = start_position[j+chopped_len];
                }
                before_len -= chopped_len;
                start_position[j]='\0';
            }
            else{
                i = temp;
            }
        }
		//remove the comma
		for (int i = 0; i <= token_len; i++){
            if (token[i] == ','){
                token[i] = '\0';
            }
		}
        // Split each token by colon
        char *key = strtok(token, colon);
        char *value = strtok(NULL, colon);

        if (key != NULL && value != NULL) {
            // Check if the key is the one you want
            if (strcmp(key, "time") == 0) {
				while(value != NULL) {
                	char *hour_char = value;
                	char *minutes_char = strtok(NULL, colon);
                	newAircraft.hour = atoi(hour_char);
                	newAircraft.minutes = atoi(minutes_char);
					value = strtok(NULL, colon);
				}
            } 
            else if (strcmp(key, "#ADS-B") == 0) {
                newAircraft.ID = atoi(value);
            } 
            else if (strcmp(key, "N") == 0) {
                newAircraft.north = atof(value);
            } 
            else if (strcmp(key, "E") == 0) {
                newAircraft.east = atof(value);
            } 
            else if (strcmp(key, "alt") == 0) {
                newAircraft.altitude = atoi(value);
            } 
            else if (strcmp(key, "head") == 0) {
                double angle_degree = atof(value);
                newAircraft.heading = angle_degree * (M_PI / 180);
            } 
            else if (strcmp(key, "speed") == 0) {
                newAircraft.speed = atof(value) * 3.6; //in km/h
                //check if aircraft is within area of operation
                double distance = sqrt(pow(newAircraft.east, 2) + pow(newAircraft.north, 2));
                if (distance > MAX_RADIUS){
                    printf("Aircraft (ID: %d) not currently in area of operation\n", newAircraft.ID);
                    return 0;
                }
                addADSB(aircrafts, &newAircraft);
				return 1;
            }
        }
        strcpy(input_copy, start_position);
        // Get the next token
        token = strtok(input_copy, comma);
    }
    return 0;
}

int processRequest(char *input, AircraftArray *aircrafts, int num_aircraft, int num_command){
    char requestID[20];
    char hour_current_char[3];
    double hour_current;
    char minutes_current_char[3];
    double minutes_current;

    //identifying current time
    for (int i = 6; input[i] != ':'; i++){
        hour_current_char[i - 6] = input[i];
    }
    hour_current = atoi(hour_current_char);
    for (int i = 9; input[i] != ',' && input[i] != '\n'; i++){
        minutes_current_char[i - 9] = input[i];
    }
    minutes_current = atoi(minutes_current_char);

    //identify request
    int i = INDEX_REQUEST; 
    while(1){
        if (input[i] == ',' || input[i] == '\n'){
            requestID[i - INDEX_REQUEST] = '\0';
			break;
        }
        requestID[i - INDEX_REQUEST] = input[i];
        i++;
    }
    
    //Request: close the program
    if (strcmp(requestID, "close") == 0){
		printf("closing\n");
        return 0;
    }

    //Request: return current estimated aircraft position
    if (strcmp(requestID, "est_pos") == 0){
        char search_ID_char[4];
        int index_search_ID = 20;
        for(int i = index_search_ID; input[i] != '\n'; i++) {
            search_ID_char[i - index_search_ID] = input[i];
        }
        int search_ID = atoi(search_ID_char);
        int *had_ID = (int*)calloc(num_aircraft, sizeof(int));
        int index_had_ID = 0;
        double east_est[num_aircraft];
        double north_est[num_aircraft];
        double north_velocity, east_velocity;
        double deltaT;
        int STOP = 1;

        for(int i = 0; i < num_aircraft; i++) {
            int sameID = 0;
            if (search_ID == aircrafts->data[i].ID){
                STOP = 0;
                for(int j = 0; j < num_aircraft; j++) {
                    if (search_ID == had_ID[j]) {
                        north_velocity = aircrafts->data[i].speed * sin(aircrafts->data[i].heading);
                        east_velocity = aircrafts->data[i].speed * cos(aircrafts->data[i].heading);
                        deltaT = (hour_current - aircrafts->data[i].hour) + (minutes_current - aircrafts->data[i].minutes) / 60; // in hours
                        north_est[j] = aircrafts->data[i].north + north_velocity * deltaT;
                        east_est[j] = aircrafts->data[i].east + east_velocity * deltaT;
                        sameID = 1;
                    }
                }
                if (sameID == 0) {
                    had_ID[index_had_ID] = search_ID;
                    north_velocity = aircrafts->data[i].speed * sin(aircrafts->data[i].heading); // in km/h
                    east_velocity = aircrafts->data[i].speed * cos(aircrafts->data[i].heading); // in km/h
                    deltaT = (hour_current - aircrafts->data[i].hour) + (minutes_current - aircrafts->data[i].minutes) / 60; //in hours
                    north_est[index_had_ID] = aircrafts->data[i].north + north_velocity * deltaT; //in km
                    east_est[index_had_ID] = aircrafts->data[i].east + east_velocity * deltaT; // in km
                    index_had_ID++;
                }
            }
        }
        if (STOP == 1) {
            printf("Aircraft (ID:%d) not currently in area of operation\n", search_ID);
            return 1;
        }
        else {
            double distance_est;
            for (int i = 0; i < num_aircraft; i++) {
                if (search_ID == had_ID[i]) {
                    distance_est = sqrt( pow(east_est[i], 2) + pow(north_est[i], 2) );
                    if (distance_est > MAX_RADIUS) {
                        printf("Aircraft (ID:%d) not currently in area of operation\n", search_ID);
                        break;
                    }
                    else {
                        printf("Aircraft (ID:%d): Estimated Position: N:%.1f,E:%.1f\n", had_ID[i], north_est[i], east_est[i]);
                    }
                }
            }
        }
        free(had_ID);
        return 1;
    }

    // Request: determine number of currently tracked aircraft:
    if (strcmp(requestID, "num_contacts") == 0){
        int *had_ID = (int*)calloc(num_aircraft, sizeof(int));
        int index_had_ID = 0;
        double east_est[num_aircraft];
        double north_est[num_aircraft];
        double north_velocity, east_velocity;
        double deltaT;
        int sameID;
        int tracking = 0;

        for(int i = 0; i < num_aircraft; i++) {
            sameID = 0;
            for(int j = 0; j < num_aircraft; j++) {
                if (aircrafts->data[i].ID == had_ID[j]) {
                    north_velocity = aircrafts->data[i].speed * sin(aircrafts->data[i].heading);
                    east_velocity = aircrafts->data[i].speed * cos(aircrafts->data[i].heading);
                    deltaT = (hour_current - aircrafts->data[i].hour) + (minutes_current - aircrafts->data[i].minutes) / 60; // in hours
                    north_est[j] = aircrafts->data[i].north + north_velocity * deltaT;
                    east_est[j] = aircrafts->data[i].east + east_velocity * deltaT;
                    sameID = 1;
                    }
            }
            if (sameID == 0) {
                had_ID[index_had_ID] = aircrafts->data[i].ID;
                north_velocity = aircrafts->data[i].speed * sin(aircrafts->data[i].heading); // in km/h
                east_velocity = aircrafts->data[i].speed * cos(aircrafts->data[i].heading); // in km/h
                deltaT = (hour_current - aircrafts->data[i].hour) + (minutes_current - aircrafts->data[i].minutes) / 60; //in hours
                north_est[index_had_ID] = aircrafts->data[i].north + north_velocity * deltaT; //in km
                east_est[index_had_ID] = aircrafts->data[i].east + east_velocity * deltaT; // in km
                index_had_ID++;
            }
        }
        for (int i = 0; i < index_had_ID; i++) {
            double distance_est = sqrt( pow(north_est[i], 2) + pow(east_est[i], 2) );
            if (distance_est <= MAX_RADIUS) {
                tracking++;
            }
        }
        printf("Currently tracking %d aircraft\n", tracking);
        free(had_ID);
        return 1;
    }
    
    // Request: determining potential separation issues between two aircraft
    if (strcmp(requestID, "check_separation") == 0){
        char minimum_sep_char[10];
        char search_ID_char[4];
        int index_search_ID = 29;
		int index_min_sep = index_search_ID;
        for (int i = index_search_ID; input[i] != ','; i++) {
            search_ID_char[i - index_search_ID] = input[i];
			index_min_sep++;
        }
        int search_ID = atoi(search_ID_char);
        index_min_sep += 1; //avoid comma
		for (int i = index_min_sep; input[i] != '\n'; i++) {
			minimum_sep_char[i - index_min_sep] = input[i];
		}
		double minimum_sep = atof(minimum_sep_char);
        int *had_ID = (int*)calloc(num_aircraft, sizeof(int));
        int index_had_ID = 0;
        double east_est[num_aircraft];
        double north_est[num_aircraft];
        double north_velocity[num_aircraft];
        double east_velocity[num_aircraft];
        double deltaT;
        int sameID;
        int STOP = 1;

        index_had_ID = 0;
        for(int i = 0; i < num_aircraft; i++) {
            sameID = 0;
            if (search_ID == aircrafts->data[i].ID){
                STOP = 0;
            }
            for(int j = 0; j < num_aircraft; j++) {
                if (aircrafts->data[i].ID == had_ID[j]) {
                    north_velocity[j] = aircrafts->data[i].speed * sin(aircrafts->data[i].heading);
                    east_velocity[j] = aircrafts->data[i].speed * cos(aircrafts->data[i].heading);
                    deltaT = (hour_current - aircrafts->data[i].hour) + (minutes_current - aircrafts->data[i].minutes) / 60; // in hours
                    north_est[j] = aircrafts->data[i].north + north_velocity[j] * deltaT;
                    east_est[j] = aircrafts->data[i].east + east_velocity[j] * deltaT;
                    sameID = 1;
                    break;
                }
            }
            if (sameID == 0) {
                had_ID[index_had_ID] = aircrafts->data[i].ID;
                north_velocity[index_had_ID] = aircrafts->data[i].speed * sin(aircrafts->data[i].heading); // in km/h
                east_velocity[index_had_ID] = aircrafts->data[i].speed * cos(aircrafts->data[i].heading); // in km/h
                deltaT = (hour_current - aircrafts->data[i].hour) + (minutes_current - aircrafts->data[i].minutes) / 60; //in hours
                north_est[index_had_ID] = aircrafts->data[i].north + north_velocity[index_had_ID] * deltaT; //in km
                east_est[index_had_ID] = aircrafts->data[i].east + east_velocity[index_had_ID] * deltaT; // in km
                index_had_ID++;
            }
        }
        if (STOP == 1) {
            printf("Aircraft (ID:%d) not currently in area of operation\n", search_ID);
            return 1;
        }
        else {
            double distance_est;
            for (int i = 0; i < num_aircraft; i++) {
                if (search_ID == had_ID[i]) {
                    distance_est = sqrt( pow(east_est[i], 2) + pow(north_est[i], 2) );
                    if (distance_est >= MAX_RADIUS) {
                        printf("Aircraft (ID:%d) not currently in area of operation\n", search_ID);
                        return 1;
                    }
                }
            }
        }

        for (int i = num_aircraft - num_command; i < num_aircraft; i++) {
            if (search_ID == aircrafts->data[i].ID) {
                for (int j = num_aircraft - num_command; j < num_aircraft; j++) {
                    if (aircrafts->data[i].altitude >= aircrafts->data[j].altitude){
                        int dif_altitude = aircrafts->data[i].altitude - aircrafts->data[j].altitude;
                        if (dif_altitude > MIN_ALTITUDE_DIFFERENCE) {
                            printf("No separation issues\n");
                            return 1;
                        }
                    }
                    else {
                        int dif_altitude = aircrafts->data[j].altitude - aircrafts->data[i].altitude;
                        if (dif_altitude > MIN_ALTITUDE_DIFFERENCE) {
                            printf("No separation issues\n");
                            return 1;
                        }
                    }
                }
            }
        }

        int issue_raise = 0;
        double *collisionTime = (double *)malloc(index_had_ID * sizeof(double));
        for (int k = 0; k < index_had_ID; k++) {
            collisionTime[k] = 1000;
        }
        for (int i = 0; i < index_had_ID; i++) {
            if (search_ID == had_ID[i]) {
                for (int j = 0; j < index_had_ID; j++) {
                    if (j == i) {
                        continue;
                    }
                    else {
                        double deltaNorth = north_est[j] - north_est[i];
                        double deltaEast = east_est[j] - east_est[i];
                        double deltaVelocityNorth = north_velocity[j] - north_velocity[i];
                        double deltaVelocityEast = east_velocity[j] - east_velocity[i];
                        double a_coefficient = pow(deltaVelocityNorth, 2) + pow(deltaVelocityEast, 2);
                        double b_coefficient = 2 * ((deltaVelocityNorth * deltaNorth) + (deltaVelocityEast * deltaEast));
                        double c_coefficient = pow(deltaNorth, 2) + pow(deltaEast, 2) - pow(minimum_sep, 2);
                        double discriminant = pow(b_coefficient, 2) - 4 * a_coefficient * c_coefficient;
                        if (discriminant < 0) {
                            continue;
                        }
                        else if (discriminant == 0) {
                            double deltaTimeInt = (- b_coefficient) / (2 * a_coefficient);
                            if (deltaTimeInt > 0) {
                                double crashNorth_test = north_est[i] + north_velocity[i] * deltaTimeInt;
                                double crashEast_test = east_est[i] + east_velocity[i] * deltaTimeInt;
                                double radius_est = sqrt(pow(crashNorth_test, 2) + pow(crashEast_test, 2));
                                if (radius_est >= MAX_RADIUS) {
                                    continue;
                                }
                                else {
                                    collisionTime[j] = deltaTimeInt;
                                    issue_raise = 1;
                                    continue;
                                }
                            }
                            else {
                                continue;
                            }
                        }
                        else if (discriminant > 0) {
                            double deltaTimeInt_first = ((sqrt(discriminant) - b_coefficient) / (2 * a_coefficient));
                            double deltaTimeInt_second = ((-sqrt(discriminant) - b_coefficient) / (2 * a_coefficient));
                            if ((deltaTimeInt_first > 0) && (deltaTimeInt_second < 0)) {
                                collisionTime[j] = deltaTimeInt_first;
                                issue_raise = 1;
                                continue;                  
                            }
                            else if ((deltaTimeInt_first < 0) && (deltaTimeInt_second > 0)){
                                collisionTime[j] = deltaTimeInt_second;
                                issue_raise = 1;
                                continue;
                            }
                            else if ((deltaTimeInt_first > 0) && (deltaTimeInt_second > 0)) {
                                if (deltaTimeInt_first > deltaTimeInt_second) {
                                    collisionTime[j] = deltaTimeInt_second;
                                    issue_raise = 1;
                                    continue;
                                }
                                else {
                                    collisionTime[j] = deltaTimeInt_first;
                                    issue_raise = 1;
                                    continue;
                                }
                            }
                            else if ((deltaTimeInt_first < 0) && (deltaTimeInt_second < 0)){
                                continue;
                            }
                        }
                    }
                }
                if (issue_raise == 1) {
                    double crash = collisionTime[0];
                    for (int k = 0; k < index_had_ID; k++) {
                        if (crash > collisionTime[k]) {
                            crash = collisionTime[k];
                        }
                    }
                    double crashNorth = north_est[i] + north_velocity[i] * crash;
                    double crashEast = east_est[i] + east_velocity[i] * crash;
                    printf("Separation issue: N:%.1f,E:%.1f\n", crashNorth, crashEast);
                    free(collisionTime);
                }
                else {
                    printf("No separation issues\n");
                    break;
                }
            }
        }
    }

    return 1;
}
