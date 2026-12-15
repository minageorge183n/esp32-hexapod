//==============================================================================
//Lynxmotion Phoenix Clone
//
//Version:    3.1
//Date:       09-04-2018
//Programmer: Jeroen Janssen    (Xan)   - Main code
//            Kurt Eckhardt     (KurtE) - Converted to arduino
//            Lex van Teeffelen (Lexons)- Converted to AliExpress Hexapod
//            misbah najh       (misbah)- Converted movement work better 
// Ported to ESP32-S3 + 2x PCA9685 + browser (WebSocket) control.
//==============================================================================

#ifndef HEX_CFG_PHOENIX3_H
#define HEX_CFG_PHOENIX3_H

// OPT_GPPLAYER needs an SSC32 with stored sequences, not available with PCA9685
#define OPT_SINGLELEG

#define DBGSerial Serial      // Arduino IDE: set "USB CDC On Boot: Enabled"
//#define DEBUG_IOPINS

#define USEWEB
#define USE_PCA9685

//==============================================================================
//[ESP32-S3 pin configuration]
// Avoid GPIO 26-37 on N16R8 (flash + octal PSRAM) and GPIO 0/3/45/46 (strapping).
// buzzer removed (no SOUND_PIN)
#define I2C_SDA_PIN  8
#define I2C_SCL_PIN  9
#define I2C_FREQ     400000

//==============================================================================
//[OPTIONAL low-current settings - UNTESTED, both OFF by default]
// LOW_CURRENT_PROFILE 1: start with the gentlest gait (Wave 24: one leg lifted at a time,
//   five legs carry the body), a lower foot lift, and slower moves. Gaits can still be
//   changed with SELECT. Lowers peak load; it does not remove the standing (holding) current.
#define LOW_CURRENT_PROFILE   0
#define LC_GAIT_INDEX         4      // 0 Ripple12, 1 Tripod8, 2 TripleTripod12, 3 TripleTripod16, 4 Wave24, 5 Tripod6
#define LC_LEG_LIFT           35     // mm foot lift (normal 50, "high lift" 80)
#define LC_SPEED_CONTROL      250    // ms added to every move (normal 100); larger = slower
// SOFT_START_SERVOS 1: when the robot is switched on, energise the legs one after another
//   instead of all 18 servos at once (reduces the start-up current spike / brownout risk).
//   Legs not yet energised stay limp for up to 6 x SOFT_START_STAGGER_MS. Start with the
//   robot lifted off the ground.
#define SOFT_START_SERVOS     0
#define SOFT_START_STAGGER_MS 150

//==============================================================================
//[Wi-Fi access point]
#define WIFI_AP_SSID "Hexapod"
#define WIFI_AP_PASS "12345678"   // min 8 characters

//==============================================================================
//[PCA9685 configuration]
// Servo "pin" numbers below keep the old SSC32 numbering:
//   0-15  -> PCA9685 board 0 (address PCA_ADDR_0), channel = pin
//   16-31 -> PCA9685 board 1 (address PCA_ADDR_1), channel = pin - 16
// Right legs on board 0, left legs on board 1.
#define PCA_ADDR_0   0x40
#define PCA_ADDR_1   0x41         // bridge solder pad A0 on the second board
#define PCA_OSC_HZ   25000000UL   // tune if servo centre is off (typ. 24-27 MHz)
#define SERVO_MIN_US 500
#define SERVO_MAX_US 2500

//==============================================================================
//[Servo channel configuration]
#define cRRCoxaPin      0   //Rear Right leg Hip Horizontal (coxa)
#define cRRFemurPin     1   //Rear Right leg Hip Vertical (femur)
#define cRRTibiaPin     2   //Rear Right leg Knee (tibia)

#define cRMCoxaPin      4   //Middle Right leg Hip Horizontal (coxa)
#define cRMFemurPin     5   //Middle Right leg Hip Vertical (femur)
#define cRMTibiaPin     6   //Middle Right leg Knee (tibia)

#define cRFCoxaPin      8   //Front Right leg Hip Horizontal (coxa)
#define cRFFemurPin     9   //Front Right leg Hip Vertical (femur)
#define cRFTibiaPin     10   //Front Right leg Knee (tibia)

#define cLRCoxaPin      16   //Rear Left leg Hip Horizontal (coxa)
#define cLRFemurPin     17   //Rear Left leg Hip Vertical (femur)
#define cLRTibiaPin     18   //Rear Left leg Knee (tibia)

#define cLMCoxaPin      20   //Middle Left leg Hip Horizontal (coxa)
#define cLMFemurPin     21   //Middle Left leg Hip Vertical (femur)
#define cLMTibiaPin     22   //Middle Left leg Knee (tibia)

#define cLFCoxaPin      24   //Front Left leg Hip Horizontal (coxa)
#define cLFFemurPin     25   //Front Left leg Hip Vertical (femur)
#define cLFTibiaPin     26   //Front Left leg Knee (tibia)

//==============================================================================
//[Femur (vertical hip) direction flip]
// Set to 1 to reverse the femur direction of that side (fixes legs that lift DOWN).
// Inv and Min/Max limits are flipped together below. Lift the body off the ground for the first test.
#define FEMUR_FLIP_RIGHT 0
#define FEMUR_FLIP_LEFT  0
// [Middle legs only] قلب اتجاه الـ femur والـ tibia للرجلين الوسطانيين بس
#define FEMUR_FLIP_RIGHT_MID 1
#define FEMUR_FLIP_LEFT_MID  1
#define TIBIA_FLIP_RIGHT_MID 1
#define TIBIA_FLIP_LEFT_MID  1

//==============================================================================
//[Inverse Servo Direction]
#define cRRCoxaInv  0
#define cRMCoxaInv  0
#define cRFCoxaInv  0
#define cRRFemurInv (0 ^ FEMUR_FLIP_RIGHT)
#define cRMFemurInv (0 ^ FEMUR_FLIP_RIGHT ^ FEMUR_FLIP_RIGHT_MID)
#define cRFFemurInv (0 ^ FEMUR_FLIP_RIGHT)
#define cRRTibiaInv 0
#define cRMTibiaInv (0 ^ TIBIA_FLIP_RIGHT_MID)
#define cRFTibiaInv 0

#define cLRCoxaInv  1
#define cLMCoxaInv  1
#define cLFCoxaInv  1
#define cLRFemurInv (1 ^ FEMUR_FLIP_LEFT)
#define cLMFemurInv (1 ^ FEMUR_FLIP_LEFT ^ FEMUR_FLIP_LEFT_MID)
#define cLFFemurInv (1 ^ FEMUR_FLIP_LEFT)
#define cLRTibiaInv 1
#define cLMTibiaInv (1 ^ TIBIA_FLIP_LEFT_MID)
#define cLFTibiaInv 1

//==============================================================================
//[Min/Max angles]
#define cRRCoxaMin1   -260       //Mechanical limits of the Right Rear Leg
#define cRRCoxaMax1   740
#define cRRFemurMin1  (FEMUR_FLIP_RIGHT ? (-(950)) : (-1010))
#define cRRFemurMax1  (FEMUR_FLIP_RIGHT ? (-(-1010)) : (950))
#define cRRTibiaMin1  -1060
#define cRRTibiaMax1  770

#define cRMCoxaMin1   -530      //Mechanical limits of the Right Middle Leg
#define cRMCoxaMax1   530
#define cRMFemurMin1  ((FEMUR_FLIP_RIGHT ^ FEMUR_FLIP_RIGHT_MID) ? (-(950)) : (-1010))
#define cRMFemurMax1  ((FEMUR_FLIP_RIGHT ^ FEMUR_FLIP_RIGHT_MID) ? (-(-1010)) : (950))
#define cRMTibiaMin1  (TIBIA_FLIP_RIGHT_MID ? (-(770)) : (-1060))
#define cRMTibiaMax1  (TIBIA_FLIP_RIGHT_MID ? (-(-1060)) : (770))

#define cRFCoxaMin1   -580      //Mechanical limits of the Right Front Leg
#define cRFCoxaMax1   740
#define cRFFemurMin1  (FEMUR_FLIP_RIGHT ? (-(950)) : (-1010))
#define cRFFemurMax1  (FEMUR_FLIP_RIGHT ? (-(-1010)) : (950))
#define cRFTibiaMin1  -1060
#define cRFTibiaMax1  770

#define cLRCoxaMin1   -740      //Mechanical limits of the Left Rear Leg
#define cLRCoxaMax1   260
#define cLRFemurMin1  (FEMUR_FLIP_LEFT ? (-(1010)) : (-950))
#define cLRFemurMax1  (FEMUR_FLIP_LEFT ? (-(-950)) : (1010))
#define cLRTibiaMin1  -770
#define cLRTibiaMax1  1060

#define cLMCoxaMin1   -530      //Mechanical limits of the Left Middle Leg
#define cLMCoxaMax1   530
#define cLMFemurMin1  ((FEMUR_FLIP_LEFT ^ FEMUR_FLIP_LEFT_MID) ? (-(1010)) : (-950))
#define cLMFemurMax1  ((FEMUR_FLIP_LEFT ^ FEMUR_FLIP_LEFT_MID) ? (-(-950)) : (1010))
#define cLMTibiaMin1  (TIBIA_FLIP_LEFT_MID ? (-(1060)) : (-770))
#define cLMTibiaMax1  (TIBIA_FLIP_LEFT_MID ? (-(-770)) : (1060))

#define cLFCoxaMin1   -740      //Mechanical limits of the Left Front Leg
#define cLFCoxaMax1   580
#define cLFFemurMin1  (FEMUR_FLIP_LEFT ? (-(1010)) : (-950))
#define cLFFemurMax1  (FEMUR_FLIP_LEFT ? (-(-950)) : (1010))
#define cLFTibiaMin1  -770
#define cLFTibiaMax1  1060

//==============================================================================
//[Leg dimensions]
//Universal dimensions for each leg in mm
//Set up for the AliExpress Phoenix Clones!
#define cXXCoxaLength     29     // This is for CH3-R with Type 3 legs
#define cXXFemurLength    76
#define cXXTibiaLength    106

#define cRRCoxaLength     cXXCoxaLength         //Right Rear leg
#define cRRFemurLength    cXXFemurLength
#define cRRTibiaLength    cXXTibiaLength

#define cRMCoxaLength     cXXCoxaLength         //Right middle leg
#define cRMFemurLength    cXXFemurLength
#define cRMTibiaLength    cXXTibiaLength

#define cRFCoxaLength     cXXCoxaLength         //Rigth front leg
#define cRFFemurLength    cXXFemurLength
#define cRFTibiaLength    cXXTibiaLength

#define cLRCoxaLength     cXXCoxaLength         //Left Rear leg
#define cLRFemurLength    cXXFemurLength
#define cLRTibiaLength    cXXTibiaLength

#define cLMCoxaLength     cXXCoxaLength         //Left middle leg
#define cLMFemurLength    cXXFemurLength
#define cLMTibiaLength    cXXTibiaLength

#define cLFCoxaLength     cXXCoxaLength         //Left front leg
#define cLFFemurLength    cXXFemurLength
#define cLFTibiaLength    cXXTibiaLength

//==============================================================================
//[Body dimensions in mm]
#define cRRCoxaAngle1    -600   //Default Coxa setup angle, decimals = 1
#define cRMCoxaAngle1    0      //Default Coxa setup angle, decimals = 1
#define cRFCoxaAngle1    600    //Default Coxa setup angle, decimals = 1
#define cLRCoxaAngle1    -600   //Default Coxa setup angle, decimals = 1
#define cLMCoxaAngle1    0      //Default Coxa setup angle, decimals = 1
#define cLFCoxaAngle1    600    //Default Coxa setup angle, decimals = 1

#define cRROffsetX       -43     //Distance X from center of the body to the Right Rear coxa
#define cRROffsetZ       73      //Distance Z from center of the body to the Right Rear coxa

#define cRMOffsetX       -51     //Distance X from center of the body to the Right Middle coxa
#define cRMOffsetZ       0       //Distance Z from center of the body to the Right Middle coxa

#define cRFOffsetX       -43     //Distance X from center of the body to the Right Front coxa
#define cRFOffsetZ       -73     //Distance Z from center of the body to the Right Front coxa

#define cLROffsetX       43      //Distance X from center of the body to the Left Rear coxa
#define cLROffsetZ       73      //Distance Z from center of the body to the Left Rear coxa

#define cLMOffsetX       51      //Distance X from center of the body to the Left Middle coxa
#define cLMOffsetZ       0       //Distance Z from center of the body to the Left Middle coxa

#define cLFOffsetX       43      //Distance X from center of the body to the Left Front coxa
#define cLFOffsetZ       -73     //Distance Z from center of the body to the Left Front coxa

//==============================================================================
//[Start positions legs]
#define cHexInitXZ       105
#define CHexInitXZCos60  53     // COS(60) = .5
#define CHexInitXZSin60  91     // sin(60) = .866
#define CHexInitY        25

#define cRRInitPosX      CHexInitXZCos60      //Start positions of the Right Rear leg
#define cRRInitPosY      CHexInitY
#define cRRInitPosZ      CHexInitXZSin60

#define cRMInitPosX      cHexInitXZ           //Start positions of the Right Middle leg
#define cRMInitPosY      CHexInitY
#define cRMInitPosZ      0

#define cRFInitPosX      CHexInitXZCos60      //Start positions of the Right Front leg
#define cRFInitPosY      CHexInitY
#define cRFInitPosZ      -CHexInitXZSin60

#define cLRInitPosX      CHexInitXZCos60      //Start positions of the Left Rear leg
#define cLRInitPosY      CHexInitY
#define cLRInitPosZ      CHexInitXZSin60

#define cLMInitPosX      cHexInitXZ           //Start positions of the Left Middle leg
#define cLMInitPosY      CHexInitY
#define cLMInitPosZ      0

#define cLFInitPosX      CHexInitXZCos60      //Start positions of the Left Front leg
#define cLFInitPosY      CHexInitY
#define cLFInitPosZ      -CHexInitXZSin60

//==============================================================================
#endif // HEX_CFG_PHOENIX3_H
