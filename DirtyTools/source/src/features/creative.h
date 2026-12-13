#pragma once
namespace creative {
unsigned DeliveryMessage();
void ReceiveDelivery(unsigned long long ticket, bool duringPresent);
bool CanvasActive();
bool BackFromCanvas();
bool DrawCanvas();
void DrawToolControls();
void SetCategory(int category);
}
