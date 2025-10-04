// libcxx_mangled_stubs.cpp
// Linker-only stubs for std::__1 (libc++). Runtime usage will be undefined.
// Focused strictly on std::__1 symbols you provided.

extern "C" {

// ----- libc++ helpers -----
void _ZNSt3__112__next_primeEm() {}
void _ZNSt3__120__throw_system_errorEiPKc() {}
void _ZNSt3__119__thread_local_dataEv() {}
void _ZNSt3__122__libcpp_verbose_abortEPKcz() {}

// ----- std::__1::string (char) -----
void _ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEE6__initEPKcm() {}
void _ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEE6__initEmc() {}
void _ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEE6appendEPKc() {}
void _ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEE6appendEPKcm() {}
void _ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEE6assignEPKc() {}
void _ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEE6insertEmPKc() {}
void _ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEE7reserveEm() {}
void _ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEC1ERKS5_() {}
void _ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEC1ERKS5_mmRKS4_() {}
void _ZNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEED1Ev() {}

// operator+(const char*, const std::__1::basic_string<char>&)
void _ZNSt3__1plIcNS_11char_traitsIcEENS_9allocatorIcEEEENS_12basic_stringIT_T0_T1_EEPKS6_RKS9_() {}

// const methods
void _ZNKSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEE4copyEPcmm() {}
void _ZNKSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEE4findEcm() {}

// ----- std::__1::ostream (char) -----
void _ZNSt3__113basic_ostreamIcNS_11char_traitsIcEEE6sentryC1ERS3_() {}
void _ZNSt3__113basic_ostreamIcNS_11char_traitsIcEEE6sentryD1Ev() {}
void _ZNSt3__113basic_ostreamIcNS_11char_traitsIcEEED2Ev() {}
void _ZNSt3__113basic_ostreamIcNS_11char_traitsIcEEElsEi() {}
void _ZNSt3__113basic_ostreamIcNS_11char_traitsIcEEElsEj() {}

// ----- std::__1::ios_base / basic_ios -----
void _ZNKSt3__18ios_base6getlocEv() {}
void _ZNSt3__18ios_base33__set_badbit_and_consider_rethrowEv() {}
void _ZNSt3__18ios_base4initEPv() {}
void _ZNSt3__18ios_base5clearEj() {}
void _ZNSt3__19basic_iosIcNS_11char_traitsIcEEED2Ev() {}

// vtables (data symbols)
void* _ZTVNSt3__18ios_baseE = (void*)0;
void* _ZTVNSt3__19basic_iosIcNS_11char_traitsIcEEEE = (void*)0;

// ----- std::__1::locale / facets -----
void _ZNSt3__16localeD1Ev() {}
void* _ZNSt3__15ctypeIcE2idE = (void*)0;
void _ZNKSt3__16locale9use_facetERNS0_2idE() {}

// ----- std::__1::thread / __thread_struct -----
void _ZNSt3__16thread4joinEv() {}
void _ZNSt3__16thread6detachEv() {}
void _ZNSt3__16threadD1Ev() {}
void _ZNSt3__115__thread_structC1Ev() {}
void _ZNSt3__115__thread_structD1Ev() {}

// ----- std::__1::mutex / recursive_mutex -----
void _ZNSt3__15mutex4lockEv() {}
void _ZNSt3__15mutex6unlockEv() {}
void _ZNSt3__15mutexD1Ev() {}

void _ZNSt3__115recursive_mutex4lockEv() {}
void _ZNSt3__115recursive_mutex6unlockEv() {}
void _ZNSt3__115recursive_mutexC1Ev() {}
void _ZNSt3__115recursive_mutexD1Ev() {}

// ----- std::__1::condition_variable -----
void _ZNSt3__118condition_variable10notify_allEv() {}
void _ZNSt3__118condition_variable4waitERNS_11unique_lockINS_5mutexEEE() {}
void _ZNSt3__118condition_variableD1Ev() {}
void _ZNSt3__118condition_variable15__do_timed_waitERNS_11unique_lockINS_5mutexEEENS_6chrono10time_pointINS5_12system_clockENS_8durationIxNS_5ratioILl1ELl1000000000EEEEEEE() {}

// ----- std::__1::chrono clocks -----
void _ZNSt3__16chrono12steady_clock3nowEv() {}
void _ZNSt3__16chrono12system_clock3nowEv() {}

// ----- std::__1::basic_streambuf<char> -----
void _ZNSt3__115basic_streambufIcNS_11char_traitsIcEEEC2Ev() {}
void _ZNSt3__115basic_streambufIcNS_11char_traitsIcEEED2Ev() {}

// ----- std::__1::shared_ptr internals -----
void _ZNSt3__119__shared_weak_count14__release_weakEv() {}
void _ZNSt3__119__shared_weak_count4lockEv() {}
void _ZNSt3__119__shared_weak_countD2Ev() {}
void* _ZTVNSt3__114__shared_countE = (void*)0;
void* _ZTVNSt3__119__shared_weak_countE = (void*)0;

// ----- std::__1::ostringstream / stringbuf vtables -----
void* _ZTTNSt3__119basic_ostringstreamIcNS_11char_traitsIcEENS_9allocatorIcEEEE = (void*)0;
void* _ZTVNSt3__119basic_ostringstreamIcNS_11char_traitsIcEENS_9allocatorIcEEEE = (void*)0;
void* _ZTVNSt3__115basic_stringbufIcNS_11char_traitsIcEENS_9allocatorIcEEEE = (void*)0;

// ----- std::__1::to_string overloads (free functions) -----
void _ZNSt3__19to_stringEd() {}
void _ZNSt3__19to_stringEf() {}
void _ZNSt3__19to_stringEi() {}
void _ZNSt3__19to_stringEj() {}
void _ZNSt3__19to_stringEm() {}

} // extern "C"

// libcxx_mangled_stubs_extra.cpp
// Additions to satisfy remaining std::__1 mangled symbols.
// Linker-only stubs. Runtime behavior will be undefined.

extern "C" {

  // std::__1::__shared_weak_count::__get_deleter(std::type_info const&) const
  // Mangled: _ZNKSt3__119__shared_weak_count13__get_deleterERKSt9type_info
  void _ZNKSt3__119__shared_weak_count13__get_deleterERKSt9type_info() {}

  // std::__1::condition_variable::__do_timed_wait(
  //   std::__1::unique_lock<std::__1::mutex>&,
  //   std::__1::chrono::time_point<
  //     std::__1::chrono::system_clock,
  //     std::__1::chrono::duration<long long, std::__1::ratio<1, 1000000000>>
  //   >
  // )
  // Mangled: _ZNSt3__118condition_variable15__do_timed_waitERNS_11unique_lockINS_5mutexEEENS_6chrono10time_pointINS5_12system_clockENS5_8durationIxNS_5ratioILl1ELl1000000000EEEEEEE
  void _ZNSt3__118condition_variable15__do_timed_waitERNS_11unique_lockINS_5mutexEEENS_6chrono10time_pointINS5_12system_clockENS5_8durationIxNS_5ratioILl1ELl1000000000EEEEEEE() {}

} // extern "C"
