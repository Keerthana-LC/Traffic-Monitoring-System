#define GREEN_DELAY 5000   // Green light duration (5 seconds)
#define YELLOW_DELAY 2000  // Yellow light duration (2 seconds)
#define NUM_ROADS 3

// LED pins for each road
int greenLEDs[NUM_ROADS] = {2, 5, 8};
int yellowLEDs[NUM_ROADS] = {3, 6, 9};
int redLEDs[NUM_ROADS] = {10, 11, 12}; // Use digital pins for red LEDs

// Ultrasonic sensor pins (Trig and Echo) using analog pins
int trigPins[NUM_ROADS] = {A0, A2, A4};
int echoPins[NUM_ROADS] = {A1, A3, A5};

// Minimum distance to detect an object (15 cm)
const int detectionThreshold = 10;  // Increased from 3 to 10 cm
const int maxDistance = 400;    // Maximum reasonable distance for object detection

// Function to measure distance using the ultrasonic sensor
long measureDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);  // Ensure the trigger pin is LOW for 2 microseconds
  digitalWrite(trigPin, HIGH);  // Send a pulse
  delayMicroseconds(10);  // 10 microseconds high pulse
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // 30ms timeout
  if (duration == 0) {
    return -1; // Indicate a failed reading if duration is 0
  }

  long distance = (duration * 0.034) / 2; // Convert pulse duration to distance in cm
  return distance > 0 && distance <= maxDistance ? distance : -1; // Ensure valid distance reading
}

void setup() {
  Serial.begin(9600);

  // Initialize LED pins as OUTPUT
  for (int i = 0; i < NUM_ROADS; i++) {
    pinMode(greenLEDs[i], OUTPUT);
    pinMode(yellowLEDs[i], OUTPUT);
    pinMode(redLEDs[i], OUTPUT);
    pinMode(trigPins[i], OUTPUT);
    pinMode(echoPins[i], INPUT);
  }

  // Start with all roads having red light
  for (int i = 0; i < NUM_ROADS; i++) {
    digitalWrite(greenLEDs[i], LOW);
    digitalWrite(yellowLEDs[i], LOW);
    digitalWrite(redLEDs[i], HIGH);
  }
}

// Function to check sensors and immediately switch lights if an object is detected
int checkSensorsAndControlLights() {
  int sensorsDetecting = 0;

  for (int road = 0; road < NUM_ROADS; road++) {
    long distance = measureDistance(trigPins[road], echoPins[road]);

    // Debug: Print distance readings
    Serial.print("Road ");
    Serial.print(road + 1);
    Serial.print(" Distance: ");
    Serial.println(distance);

    // Check if the distance is within the detection threshold
    if (distance != -1 && distance < detectionThreshold) {
      sensorsDetecting++; // Count this sensor as detecting an object
    }
  }

  // If all three sensors are detecting objects, return 0 for cyclic operation
  if (sensorsDetecting == NUM_ROADS) {
    Serial.println("All sensors are detecting objects. Running normal cyclic mode.");
    return 0; // Return 0 to indicate no prioritization, enabling cyclic operation
  }

  // Otherwise, handle the detected road
  for (int road = 0; road < NUM_ROADS; road++) {
    long distance = measureDistance(trigPins[road], echoPins[road]);

    if (distance != -1 && distance < detectionThreshold) {
      // Object detected on this road; activate its green LED and disable others
      for (int i = 0; i < NUM_ROADS; i++) {
        digitalWrite(greenLEDs[i], LOW);
        digitalWrite(yellowLEDs[i], LOW);
        digitalWrite(redLEDs[i], HIGH);
      }

      // Turn on the green light for the detected road only
      digitalWrite(greenLEDs[road], HIGH);
      digitalWrite(redLEDs[road], LOW);
      digitalWrite(yellowLEDs[road], LOW);

      Serial.print("Object detected on Road ");
      Serial.println(road + 1);

      return road + 1;  // Return the road number where the object was detected
    }
  }

  delay(2000);  // Small delay for stabilization before returning
  return 0;  // Return 0 if no object is detected, allowing cyclic rotation
}

// Function to rotate the traffic lights through all roads if no object is detected
void rotateTrafficLights() {
  for (int road = 0; road < NUM_ROADS; road++) {
    // Check if an object is detected before changing lights
    if (checkSensorsAndControlLights() != 0) {
      return; // If object is detected, exit and don't rotate lights
    }

    // Set all LEDs to red at the start of each cycle
    for (int i = 0; i < NUM_ROADS; i++) {
      digitalWrite(greenLEDs[i], LOW);
      digitalWrite(yellowLEDs[i], LOW);
      digitalWrite(redLEDs[i], HIGH);
    }

    // Turn on yellow for the current road
    digitalWrite(redLEDs[road], LOW);
    digitalWrite(yellowLEDs[road], HIGH);
    delay(YELLOW_DELAY);

    // Check again for object detection before switching to green
    if (checkSensorsAndControlLights() != 0) {
      return;
    }

    // Turn on green for the current road
    digitalWrite(yellowLEDs[road], LOW);
    digitalWrite(greenLEDs[road], HIGH);
    delay(GREEN_DELAY);
  }
}

void loop() {
  // Check sensors first; if an object is detected, the function will return the road number
  int detectedRoad = checkSensorsAndControlLights();

  // If all three sensors are detecting objects, enter cyclic mode
  if (detectedRoad == 0) {
    rotateTrafficLights();  // Rotate the lights cyclically
  } else {
    // If an object is detected, hold the detected road's green light for a short delay for stability
    delay(200);  // Small delay for stable LED output when an object is detected
  }
}