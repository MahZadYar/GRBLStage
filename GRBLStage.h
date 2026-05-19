#pragma once

#include "DeviceBase.h"
#include <string>

class GRBLXYStage : public CXYStageBase<GRBLXYStage> {
public:
    GRBLXYStage();
    ~GRBLXYStage();

    // MMDevice API
    int Initialize();
    int Shutdown();
    void GetName(char* name) const;
    bool Busy();

    // XYStage API
    int SetPositionSteps(long x, long y);
    int GetPositionSteps(long& x, long& y);
    int Home();
    int Stop();
    int SetOrigin();
    int GetLimitsUm(double& xMin, double& xMax, double& yMin, double& yMax);
    int GetLimitsMm(double& xMin, double& xMax, double& yMin, double& yMax);
    int GetStepLimits(long& xMin, long& xMax, long& yMin, long& yMax);
    int IsXYStageSequenceable(bool& isSequenceable) const;
    double GetStepSizeXUm() { return stepSizeUm_; }
    double GetStepSizeYUm() { return stepSizeUm_; }

    // Action handlers for properties
    int OnPort(MM::PropertyBase* pProp, MM::ActionType eAct);
    int OnStepSizeUm(MM::PropertyBase* pProp, MM::ActionType eAct);

private:
    int SendCommand(const std::string& command);
    int GetPositionFromStatus(double& x, double& y);
    int UpdateStatus();
    int ClearBuffer();

    std::string port_;
    double stepSizeUm_;
    bool initialized_;
    
    // Cached position
    double currentX_;
    double currentY_;
};
