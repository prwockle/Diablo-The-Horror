#include "stdafx.h"
#include "CXBOXController.h"


CXBOXController::CXBOXController(int playerNumber)
{
	// Set the Controller Number
	_controllerNum = playerNumber - 1;
}

void CXBOXController::SetControllerNumber(int controllerNum)
{
	_controllerNum = controllerNum;
}

XINPUT_STATE CXBOXController::GetState()
{
	// Zeroise the state
	ZeroMemory(&_controllerState, sizeof(XINPUT_STATE));

	// Get the state
	if( _controllerNum >= 0 ) XInputGetState(_controllerNum, &_controllerState); // (horror) -1 = no pad

	return _controllerState;
}

bool CXBOXController::IsConnected()
{
	// Zeroise the state
	ZeroMemory(&_controllerState, sizeof(XINPUT_STATE));

	// Get the state
	if( _controllerNum < 0 ) return false; // (horror) no pad assigned to this copy of the game
	DWORD Result = XInputGetState(_controllerNum, &_controllerState);

	if(Result == ERROR_SUCCESS)
	{
		return true;
	}
	else
	{
		return false;
	}
}

void CXBOXController::Vibrate(int leftVal, int rightVal)
{
	// Create a Vibraton State
	XINPUT_VIBRATION Vibration;

	// Zeroise the Vibration
	ZeroMemory(&Vibration, sizeof(XINPUT_VIBRATION));

	// Set the Vibration Values
	Vibration.wLeftMotorSpeed = leftVal;
	Vibration.wRightMotorSpeed = rightVal;

	// Vibrate the controller
	if( _controllerNum >= 0 ) XInputSetState(_controllerNum, &Vibration);
}

void CXBOXController::UpdateButtonsStatus()
{
	prevStatus = curStatus;
	curStatus = GetState().Gamepad.wButtons;
}

WORD CXBOXController::GetXInputGetKeystroke(const WORD key)
{
	WORD res = 0x0000;
	if (prevStatus & key) {
		if (curStatus & key)
			res = XINPUT_KEYSTROKE_REPEAT;
		else
			res = XINPUT_KEYSTROKE_KEYUP;
	} else {
		if (curStatus & key)
			res = XINPUT_KEYSTROKE_KEYDOWN;
	}
	return res;
}
