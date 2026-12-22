// Only run on disposable GitHub-hosted Windows runners.
#include "main.cpp"
#include <cstdio>
int main() {
  if (!GetEnvironmentVariableW(L"GITHUB_ACTIONS", nullptr, 0) ||
      !GetEnvironmentVariableW(L"RUNNER_TEMP", nullptr, 0))
    return 10;
  State saved{}, a{}, b{}, got{};
  if (!readState(saved))
    return 11;
  a = saved;
  a.flags |= FKF_FILTERKEYSON;
  a.wait = 100;
  a.delay = 500;
  a.repeat = 50;
  a.bounce = 0;
  if (!plan(a, b))
    return 12;
  if (!setState(saved, a))
    return 13;
  int result = 0;
  if (!readState(got) || !(got == a))
    result = 14;
  else if (!setState(a, b) || !readState(got) || !(got == b))
    result = 15;
  else if (setState(a, saved))
    result = 16;
  else if (!setState(b, a) || !readState(got) || !(got == a))
    result = 17;
  if (!readState(got) || !setState(got, saved) || !readState(got) ||
      !(got == saved))
    return 18;
  printf("Windows FilterKeys round trip and stale-write guard result %d. "
         "Original values restored.\n",
         result);
  return result;
}
