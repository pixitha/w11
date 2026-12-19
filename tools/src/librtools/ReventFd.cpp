// $Id: ReventFd.cpp 1185 2019-07-12 17:29:12Z mueller $
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2013-2019 by Walter F.J. Mueller <W.F.J.Mueller@gsi.de>
// 
// Revision History: 
// Date         Rev Version  Comment
// 2019-06-08  1161   1.1    derive from Rfd, inherit Fd
// 2018-12-18  1089   1.0.1  use c++ style casts
// 2013-01-14   475   1.0    Initial version
// 2013-01-11   473   0.5    First draft
// ---------------------------------------------------------------------------

/*!
  \brief   Implemenation of class ReventFd.
*/

#include <cstdint>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#ifndef __APPLE__
#include <sys/eventfd.h>
#endif

#include "ReventFd.hpp"

#include "Rexception.hpp"

using namespace std;

/*!
  \class Retro::ReventFd
  \brief FIXME_docs
*/

// all method definitions in namespace Retro
namespace Retro {

//------------------------------------------+-----------------------------------
//! FIXME_docs

ReventFd::ReventFd()
  : ReventFd("ReventFd::")
{}

//------------------------------------------+-----------------------------------
//! FIXME_docs

ReventFd::ReventFd(const char* cnam)
  : Rfd(cnam)
#ifdef __APPLE__
  , fWriteFd(-1), fPending(0)
#endif
{
#ifdef __APPLE__
  int fd[2];
  if (::pipe(fd) < 0)
    throw Rexception(fCnam+"ctor", "pipe() failed: ", errno);
  int flags = ::fcntl(fd[0], F_GETFL, 0);
  if (flags < 0 || ::fcntl(fd[0], F_SETFL, flags | O_NONBLOCK) < 0) {
    int err = errno;
    ::close(fd[0]);
    ::close(fd[1]);
    throw Rexception(fCnam+"ctor", "fcntl() failed: ", err);
  }
  fFd = fd[0];
  fWriteFd = fd[1];
#else
  fFd = ::eventfd(0, 0);                 // ini value = 0; no flags
  if (fFd < 0)
    throw Rexception(fCnam+"ctor", "eventfd() failed: ", errno);
#endif
}

ReventFd::~ReventFd()
{
#ifdef __APPLE__
  if (fWriteFd >= 0) ::close(fWriteFd);
#endif
}

//------------------------------------------+-----------------------------------
//! FIXME_docs

void ReventFd::Signal(uint64_t val)
{
#ifdef __APPLE__
  if (val == 0) return;
  if (val == UINT64_MAX)
    throw Rexception(fCnam+"Signal()", "invalid event counter value");
  uint64_t old = fPending.load();
  do {
    if (val > UINT64_MAX - old)
      throw Rexception(fCnam+"Signal()", "event counter overflow");
  } while (!fPending.compare_exchange_weak(old, old + val));
  if (old != 0) return;
  const char token = 1;
  int irc;
  do { irc = ::write(fWriteFd, &token, sizeof(token)); }
  while (irc < 0 && errno == EINTR);
  if (irc < 0) {
    if (errno == EAGAIN) return;          // a wake token is already pending
    throw Rexception(fCnam+"Signal()", "write() failed: ", errno);
  }
#else
  int irc = ::write(fFd, &val, sizeof(val));
  if (irc < 0)
    throw Rexception(fCnam+"Signal()", "write() failed: ", errno);
#endif
  return;
}

//------------------------------------------+-----------------------------------
//! FIXME_docs

uint64_t ReventFd::Wait()
{
#ifdef __APPLE__
  pollfd pfd = { fFd, POLLIN, 0 };
  for (;;) {
    int irc;
    do { irc = ::poll(&pfd, 1, -1); } while (irc < 0 && errno == EINTR);
    if (irc < 0) throw Rexception(fCnam+"Wait()", "poll() failed: ", errno);

    char token;
    do { irc = ::read(fFd, &token, sizeof(token)); }
    while (irc < 0 && errno == EINTR);
    if (irc < 0 && errno == EAGAIN) continue;
    if (irc < 0) throw Rexception(fCnam+"Wait()", "read() failed: ", errno);
    if (irc != sizeof(token))
      throw Rexception(fCnam+"Wait()", "short read from signal pipe");
    return fPending.exchange(0);
  }
#else
  uint64_t buf;
  int irc = ::read(fFd, &buf, sizeof(buf));
  if (irc < 0) {
    if (errno == EAGAIN) return 0;
    throw Rexception(fCnam+"Wait()", "read() failed: ", errno);
  }
  return buf;
#endif
}

} // end namespace Retro
