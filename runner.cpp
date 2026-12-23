// Only run on disposable GitHub-hosted Windows runners.
#include "main.cpp"
#include <cstdio>
int main() {
  if (!GetEnvironmentVariableW(L"GITHUB_ACTIONS", nullptr, 0) ||
      !GetEnvironmentVariableW(L"RUNNER_TEMP", nullptr, 0))
    return 10;
  // The test owns this process. Exercise real OS calls without targeting
  // another app.
  Session session;
  session.process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION |
                                    PROCESS_SET_INFORMATION | SYNCHRONIZE,
                                FALSE, GetCurrentProcessId());
  if (!session.process ||
      !SetPriorityClass(session.process, NORMAL_PRIORITY_CLASS))
    return 21;
  if (!session.sync(true) || !session.raised || session.activations != 1 ||
      GetPriorityClass(session.process) != ABOVE_NORMAL_PRIORITY_CLASS)
    return 22;
  if (!session.sync(true) || session.activations != 1)
    return 23;
  if (!session.sync(false) || session.raised ||
      GetPriorityClass(session.process) != NORMAL_PRIORITY_CLASS)
    return 24;
  if (!session.sync(true) ||
      !SetPriorityClass(session.process, BELOW_NORMAL_PRIORITY_CLASS))
    return 25;
  if (!session.sync(false) || session.process ||
      GetPriorityClass(GetCurrentProcess()) != BELOW_NORMAL_PRIORITY_CLASS)
    return 26;
  if (!SetPriorityClass(GetCurrentProcess(), NORMAL_PRIORITY_CLASS))
    return 27;
  puts("PASS - real priority transitions, duplicate focus, external change "
       "preserved");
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
