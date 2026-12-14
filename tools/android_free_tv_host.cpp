#include "live_refresh.hpp"
#include <cassert>
void free_tv_core_cases();
int main(){free_tv_core_cases();sx::live_refresh::Timer timer;timer.configure(1,0);timer.finished(0,sx::live_refresh::Outcome::success);assert(!timer.due(3599)&&timer.due(3600));timer.finished(3600,sx::live_refresh::Outcome::deferred);assert(!timer.due(3629)&&timer.due(3630));timer.finished(3630,sx::live_refresh::Outcome::failure);assert(timer.failures()==1&&timer.due(3930));}
