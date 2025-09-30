// Processing 3D Orientation Visualizer for MPU6500
import processing.serial.*;

Serial myPort;
float roll, pitch, yaw;

void setup() {
  size(600, 600, P3D);
  println(Serial.list());
  // Select your Arduino port from the list printed above
  // Make sure the port number [0] is correct.
  myPort = new Serial(this, Serial.list()[0], 115200);
  myPort.bufferUntil('\n');
}

void draw() {
  background(30);
  lights();
  
  // --- Start of Visualization section ---
  // Translate the 3D box to the center of the screen
  pushMatrix();
  translate(width/2, height/2, 0);
  rotateX(radians(pitch));
  rotateY(radians(yaw));
  rotateZ(radians(roll));
  
  fill(0, 150, 255);
  stroke(255);
  box(200, 40, 300);  // a 3D "airplane" box
  popMatrix();
  // --- End of Visualization section ---
  
  // --- HUD text section ---
  // The 'text()' function operates in 2D space by default
  // We need to move the origin back to (0,0)
  fill(255);
  textSize(20);
  
  // Position the text relative to the top-left corner (0,0)
  text("Roll: " + nf(roll,1,1), 20, 30);
  text("Pitch: " + nf(pitch,1,1), 20, 60);
  text("Yaw: " + nf(yaw,1,1), 20, 90);
}

void serialEvent(Serial p) {
  String line = p.readStringUntil('\n');
  if (line != null) {
    String[] vals = trim(line).split("\t");
    if (vals.length == 3) {
      roll  = float(vals[0]);
      pitch = float(vals[1]);
      yaw   = float(vals[2]);
    }
  }
}
