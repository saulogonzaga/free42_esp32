/******************************************************************************
  Copyright (c) 2007-2011, Intel Corp.
  All rights reserved.

  Redistribution and use in source and binary forms, with or without 
  modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice, 
      this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright 
      notice, this list of conditions and the following disclaimer in the 
      documentation and/or other materials provided with the distribution.
    * Neither the name of Intel Corporation nor the names of its contributors 
      may be used to endorse or promote products derived from this software 
      without specific prior written permission.

  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
  THE POSSIBILITY OF SUCH DAMAGE.
******************************************************************************/


// The following was copied from the Intel Decimal Floatig-Point Math Library;
// it is just enough to do the bid128/dpd128 conversion.

#ifndef INTEL_CONV_H
#define INTEL_CONV_H 1

#if defined(FP_DECNUM)

void bid_to_dpd128(void *pres, void *pba);
void bid_dpd_to_bid128(void *pres, void *pda);

void binary64_to_bid128(void *pres, double *px);

#ifndef NO_BASE_FLOAT
void bid_to_dpd32(void *pres, void *pba);
void bid_to_dpd64(void *pres, void *pba);
void bid_dpd_to_bid32(void *pres, void *pda);
void bid_dpd_to_bid64(void *pres, void *pda);

void bid128_to_binary32(float *pres, void *px);
void bid128_to_binary64(double *pres, void *px);
void bid128_to_binary128(void *pres, void *px);
void binary32_to_bid128(void *pres, float *px);
void binary128_to_bid128(void *pres, void *px);

void bid32_to_bid128(void *pres, void *px);
void bid128_to_bid32(void *pres, void *px);
void bid64_to_bid128(void *pres, void *px);
void bid128_to_bid64(void *pres, void *px);
#endif

#elif defined(FP_BINARY)

void bid128_to_binary64(double *pres, void *px);

#ifndef NO_BASE_FLOAT
void bid_to_dpd32(void *pres, void *pba);
void bid_to_dpd64(void *pres, void *pba);
void bid_to_dpd128(void *pres, void *pba);
void bid_dpd_to_bid32(void *pres, void *pda);
void bid_dpd_to_bid64(void *pres, void *pda);
void bid_dpd_to_bid128(void *pres, void *pda);

void binary64_to_bid32(void *pres, double *px);
void binary64_to_bid64(void *pres, double *px);
void binary64_to_bid128(void *pres, double *px);
void bid32_to_binary64(double *pres, void *px);
void bid64_to_binary64(double *pres, void *px);
#endif

#endif

#endif
