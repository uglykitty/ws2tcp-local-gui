#pragma once

class QWidget;

namespace WindowsTunService {
enum class State { Missing, Stopped, Active, Unavailable };
State state();
bool configure(QWidget *parent, bool install, bool start = false);
}
