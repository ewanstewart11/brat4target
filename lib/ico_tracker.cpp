#include <vector>

#include "ico_tracker.h"

ICO_tracker::ICO_tracker (const int _numNeurons, const float _learningRate)
    : numNeurons (_numNeurons), learningRate (_learningRate)
{
    for (int i = 0; i < numNeurons; i++)
    {
        w.push_back (0);
        x.push_back (0);
        accInputs.push_back (0);
    }
    // Gyro DC Offset is a constant input of 1
    x[1] += 1;
    w[0] = -1;
}

void ICO_tracker::onTargetDetected (float phi)
{
    learningStep (phi);
    setTargetAngle (phi);
    resetAccInputs ();
}

void ICO_tracker::onGyroTurn (float dphi)
{
    if (!targetAngle) return;
    setDphi (dphi);
    accumulateDPhi ();
}

void ICO_tracker::setDphi (const float dphi) { x[0] = dphi; }

void ICO_tracker::accumulateDPhi ()
{
    for (int i = 0; i < numNeurons; i++)
    {
        targetAngle = keepAngleSymmetric(targetAngle.value () + x[i] * w[i]);
        accInputs[i] += x[i];
    }
}

void ICO_tracker::learningStep (const float phi)
{
    if (!targetAngle) return;
    const float error = keepAngleSymmetric (phi - targetAngle.value ());
    for (int i = 0; i < numNeurons; i++)
    {
        w[i] += learningRate * error * accInputs[i];
    }
    printf ("dphi weight: %f, bias weight: %f\n", w[0], w[1]);
}

void ICO_tracker::resetAccInputs ()
{
    for (int i = 0; i < numNeurons; i++)
    {
        accInputs[i] = 0;
    }
}



void ICO_tracker::setTargetAngle (const float phi) { targetAngle = phi;
printf( "target Angle: %f\n", phi); }
