#include <micro_ros_arduino.h>
#include <rosidl_runtime_c/primitives_sequence_functions.h>

#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <std_msgs/msg/int32.h>
#include <sensor_msgs/msg/joy.h>
#include <rclc/executor.h>
#include <math.h>

int ButtonPin= 27;
int xLeft= 34;
int yLeft= 35;
int LedPin= 18;



int xRightVal;
int yRightVal;
int xLeftVal;
int yLeftVal;
bool CamState = false;
bool CamPrev = false;
bool ButtonState = false;
bool ButtonPrev = false;
unsigned long LastDebounce = 0;

rcl_publisher_t joy_publisher;
sensor_msgs__msg__Joy joy;

rclc_support_t support;
rcl_allocator_t allocator;
rcl_node_t node;
rcl_timer_t timer;
rclc_executor_t executor;

float normX(int v);
float normY(int v);


void joy_callback(rcl_timer_t *, int64_t) {

  bool ButtonNow = digitalRead(ButtonPin);
  unsigned long now = millis();
  
  ButtonNow=!digitalRead(ButtonPin);

  if (ButtonNow && !ButtonPrev && (now - LastDebounce > 50)) {
        ButtonState = !ButtonState; 
        digitalWrite(LedPin, ButtonState ? HIGH : LOW);
        LastDebounce = now;    
    }
    ButtonPrev = ButtonNow;

  joy.axes.data[0] = 0.0f;
  joy.axes.data[1] = normY(analogRead(yLeft));
  joy.axes.data[2] = 0.0f;
  joy.axes.data[3] = normX(analogRead(xLeft));
  joy.buttons.data[0] = ButtonState ? 1 : 0;

  rcl_publish(&joy_publisher, &joy, NULL);
}



float normX(int v) {
  float x = v / 2048.0f -1.35f;
  if (fabs(x) < 0.05f) x = 0.0f;
  return x;
}

float normY(int v) {
  float y = -1.0*(v / 2048.0f -1.35f);
  if (fabs(y) < 0.05f) y = 0.0f;
  return y;
}


void setup() {
  Serial.begin(115200);

sensor_msgs__msg__Joy__init(&joy);

rosidl_runtime_c__float__Sequence__init(&joy.axes, 4);
rosidl_runtime_c__int32__Sequence__init(&joy.buttons, 1);

for (int i = 0; i < 4; i++) joy.axes.data[i] = 0.0f;
joy.buttons.data[0] = 0;



  pinMode(xLeft, INPUT);
  pinMode(yLeft, INPUT);
  pinMode(LedPin, OUTPUT);
  pinMode(ButtonPin, INPUT_PULLUP);
  digitalWrite(LedPin, LOW);


  set_microros_wifi_transports(
   "",
   "",
   ""
    8888
  );

  allocator = rcl_get_default_allocator();
  rclc_support_init(&support, 0, NULL, &allocator);

  rclc_node_init_default(&node, "esp32_node", "", &support);

rclc_publisher_init_default(
  &joy_publisher,
  &node,
  ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, Joy),
  "commands1"
);


  rclc_timer_init_default(
    &timer,
    &support,
    RCL_MS_TO_NS(50),
    joy_callback
  );

  rclc_executor_init(&executor, &support.context, 1, &allocator);
  rclc_executor_add_timer(&executor, &timer);
}


void loop() {

  xLeftVal = analogRead(xLeft);
  yLeftVal = analogRead(yLeft);
  Serial.print("back/forward: ");
  Serial.print(xLeftVal);
  Serial.print(" rotation: ");
  Serial.println(yLeftVal);

  rclc_executor_spin_some(&executor, RCL_MS_TO_NS(10));
}




