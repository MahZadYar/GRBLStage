#include "GRBLStage.h"
#include "ModuleInterface.h"
#include <cstring>
#include <sstream>
#include <vector>

const char* g_DeviceName = "GRBL_XY_Stage";
const char* g_DeviceDesc = "GRBL based XY Stage";

MODULE_API void InitializeModuleData()
{
    RegisterDevice(g_DeviceName, MM::XYStageDevice, g_DeviceDesc);
}

MODULE_API MM::Device* CreateDevice(const char* deviceName)
{
    if (deviceName == 0) return 0;
    if (strcmp(deviceName, g_DeviceName) == 0) {
        return new GRBLXYStage();
    }
    return 0;
}

MODULE_API void DeleteDevice(MM::Device* pDevice)
{
    delete pDevice;
}

GRBLXYStage::GRBLXYStage() :
    port_("Undefined"),
    stepSizeUm_(5.0), // 5 um per step by default
    initialized_(false),
    currentX_(0.0),
    currentY_(0.0)
{
    InitializeDefaultErrorMessages();

    // Port property (pre-initialization)
    CPropertyAction* pAct = new CPropertyAction(this, &GRBLXYStage::OnPort);
    CreateProperty(MM::g_Keyword_Port, "Undefined", MM::String, false, pAct, true);

    // Step size property (pre-initialization)
    pAct = new CPropertyAction(this, &GRBLXYStage::OnStepSizeUm);
    CreateProperty("StepSizeUm", "5.0", MM::Float, false, pAct, true);
}

GRBLXYStage::~GRBLXYStage()
{
    Shutdown();
}

void GRBLXYStage::GetName(char* name) const
{
    CDeviceUtils::CopyLimitedString(name, g_DeviceName);
}

int GRBLXYStage::Initialize()
{
    if (initialized_) return DEVICE_OK;

    // Empty the serial buffer
    ClearBuffer();

    // Unlock GRBL if it starts in Alarm mode ($X)
    int ret = SendCommand("$X");
    if (ret != DEVICE_OK) return ret;

    // Set to Millimeters (G21) and Absolute coordinates (G90)
    ret = SendCommand("G21 G90");
    if (ret != DEVICE_OK) return ret;

    ret = UpdateStatus();
    if (ret != DEVICE_OK) return ret;

    initialized_ = true;
    return DEVICE_OK;
}

int GRBLXYStage::Shutdown()
{
    if (initialized_) {
        initialized_ = false;
    }
    return DEVICE_OK;
}

bool GRBLXYStage::Busy()
{
    SendCommand("?");
    // Busy logic: Check if GRBL says Run or Jog
    // Simplified for now. Real implementation needs to read response from COM port.
    return false; 
}

int GRBLXYStage::SetPositionSteps(long x, long y)
{
    double xMm = (x * stepSizeUm_) / 1000.0;
    double yMm = (y * stepSizeUm_) / 1000.0;

    std::ostringstream os;
    os << "G0 X" << xMm << " Y" << yMm;
    return SendCommand(os.str());
}

int GRBLXYStage::GetPositionSteps(long& x, long& y)
{
    double xMm, yMm;
    int ret = GetPositionFromStatus(xMm, yMm);
    if (ret != DEVICE_OK) return ret;

    x = (long)(xMm * 1000.0 / stepSizeUm_);
    y = (long)(yMm * 1000.0 / stepSizeUm_);
    return DEVICE_OK;
}

int GRBLXYStage::Home()
{
    return SendCommand("$H");
}

int GRBLXYStage::Stop()
{
    // Feed hold in GRBL
    return SendCommand("!");
}

int GRBLXYStage::SetOrigin()
{
    // Zero work coordinates (G92)
    return SendCommand("G92 X0 Y0");
}

int GRBLXYStage::GetLimitsUm(double& xMin, double& xMax, double& yMin, double& yMax)
{
    double xMinMm, xMaxMm, yMinMm, yMaxMm;
    int ret = GetLimitsMm(xMinMm, xMaxMm, yMinMm, yMaxMm);
    if (ret != DEVICE_OK) {
        return ret;
    }

    xMin = xMinMm * 1000.0;
    xMax = xMaxMm * 1000.0;
    yMin = yMinMm * 1000.0;
    yMax = yMaxMm * 1000.0;
    return DEVICE_OK;
}

int GRBLXYStage::GetLimitsMm(double& xMin, double& xMax, double& yMin, double& yMax)
{
    xMin = 0.0; xMax = 100.0; // Placeholders
    yMin = 0.0; yMax = 100.0;
    return DEVICE_OK;
}

int GRBLXYStage::GetStepLimits(long& xMin, long& xMax, long& yMin, long& yMax)
{
    double xMinMm, xMaxMm, yMinMm, yMaxMm;
    GetLimitsMm(xMinMm, xMaxMm, yMinMm, yMaxMm);
    
    xMin = (long)(xMinMm * 1000.0 / stepSizeUm_);
    xMax = (long)(xMaxMm * 1000.0 / stepSizeUm_);
    yMin = (long)(yMinMm * 1000.0 / stepSizeUm_);
    yMax = (long)(yMaxMm * 1000.0 / stepSizeUm_);
    return DEVICE_OK;
}

int GRBLXYStage::IsXYStageSequenceable(bool& isSequenceable) const
{
    isSequenceable = false;
    return DEVICE_OK;
}

int GRBLXYStage::OnPort(MM::PropertyBase* pProp, MM::ActionType eAct)
{
    if (eAct == MM::BeforeGet) {
        pProp->Set(port_.c_str());
    } else if (eAct == MM::AfterSet) {
        pProp->Get(port_);
    }
    return DEVICE_OK;
}

int GRBLXYStage::OnStepSizeUm(MM::PropertyBase* pProp, MM::ActionType eAct)
{
    if (eAct == MM::BeforeGet) {
        pProp->Set(stepSizeUm_);
    } else if (eAct == MM::AfterSet) {
        pProp->Get(stepSizeUm_);
    }
    return DEVICE_OK;
}

int GRBLXYStage::SendCommand(const std::string& command)
{
    // Send command to serial port.
    std::string termCmd = command + "\n";
    return WriteToComPort(
        port_.c_str(),
        reinterpret_cast<const unsigned char*>(termCmd.c_str()),
        static_cast<unsigned>(termCmd.size()));
}

int GRBLXYStage::UpdateStatus()
{
    double x, y;
    return GetPositionFromStatus(x, y);
}

int GRBLXYStage::GetPositionFromStatus(double& x, double& y)
{
    // Send "?" status command
    int ret = SendCommand("?");
    if (ret != DEVICE_OK) {
        x = currentX_;
        y = currentY_;
        return ret;
    }

    // Read response from serial port
    const int bufferSize = 256;
    unsigned char buffer[bufferSize];
    unsigned long bytesRead = 0;

    // Small delay to allow GRBL to respond
    CDeviceUtils::SleepMs(50);

    ret = ReadFromComPort(port_.c_str(), buffer, bufferSize, bytesRead);
    if (ret != DEVICE_OK || bytesRead == 0) {
        x = currentX_;
        y = currentY_;
        return ret;
    }

    // Parse response: "<State|MPos:x.xxx,y.yyy,z.zzz|...>"
    std::string response(reinterpret_cast<const char*>(buffer), bytesRead);

    // Find MPos section
    size_t mposStart = response.find("MPos:");
    if (mposStart == std::string::npos) {
        x = currentX_;
        y = currentY_;
        return DEVICE_OK;  // Couldn't parse, use cached values
    }

    mposStart += 5;  // Skip "MPos:"
    size_t mposEnd = response.find("|", mposStart);
    if (mposEnd == std::string::npos) {
        mposEnd = response.find(">", mposStart);
    }
    if (mposEnd == std::string::npos) {
        x = currentX_;
        y = currentY_;
        return DEVICE_OK;
    }

    std::string mposStr = response.substr(mposStart, mposEnd - mposStart);

    // Parse coordinates: x.xxx,y.yyy,z.zzz
    std::vector<double> coords;
    size_t pos = 0;
    std::string coord;
    while ((pos = mposStr.find(',')) != std::string::npos) {
        coord = mposStr.substr(0, pos);
        try {
            coords.push_back(std::stod(coord));
        } catch (...) {
            // Parsing failed, use cached values
            x = currentX_;
            y = currentY_;
            return DEVICE_OK;
        }
        mposStr.erase(0, pos + 1);
    }
    // Last coordinate
    if (!mposStr.empty()) {
        try {
            coords.push_back(std::stod(mposStr));
        } catch (...) {
            x = currentX_;
            y = currentY_;
            return DEVICE_OK;
        }
    }

    if (coords.size() >= 2) {
        x = currentX_ = coords[0];
        y = currentY_ = coords[1];
    } else {
        x = currentX_;
        y = currentY_;
    }

    return DEVICE_OK;
}

int GRBLXYStage::ClearBuffer()
{
    return PurgeComPort(port_.c_str());
}
