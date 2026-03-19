/*
 * Copyright (c) 2024 Nuclei Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 */
#include "psa_veneer.h"
#include "psa/client.h"

uint32_t tfm_psa_framework_version_veneer(void)
{
    register uintptr_t var0 __asm ("a0") = (uintptr_t)(0);
    register uintptr_t var1 __asm ("a1") = (uintptr_t)(0);
    register uintptr_t var2 __asm ("a2") = (uintptr_t)(0);
    register uintptr_t var3 __asm ("a3") = (uintptr_t)(0);
    register uintptr_t var4 __asm ("a4") = (uintptr_t)(0);
    register uintptr_t var5 __asm ("a5") = (uintptr_t)(0);
    register uintptr_t var6 __asm ("a6") = (uintptr_t)(TFM_PSA_FRAMEWORK_VERSION_FUNCID);
    register uintptr_t var7 __asm ("a7") = (uintptr_t)SFCC_MAGIC;

    __asm volatile ("fence");
    __asm volatile ("ecall"
              : "+r" (var0)
              : "r" (var1), "r" (var2), "r" (var3), "r" (var4), "r" (var5), "r" (var6), "r" (var7)
              : "memory");

    return var0;
}

uint32_t tfm_psa_version_veneer(uint32_t sid)
{
    register uintptr_t var0 __asm ("a0") = (uintptr_t)(sid);
    register uintptr_t var1 __asm ("a1") = (uintptr_t)(0);
    register uintptr_t var2 __asm ("a2") = (uintptr_t)(0);
    register uintptr_t var3 __asm ("a3") = (uintptr_t)(0);
    register uintptr_t var4 __asm ("a4") = (uintptr_t)(0);
    register uintptr_t var5 __asm ("a5") = (uintptr_t)(0);
    register uintptr_t var6 __asm ("a6") = (uintptr_t)(TFM_PSA_VERSION_FUNCID);
    register uintptr_t var7 __asm ("a7") = (uintptr_t)SFCC_MAGIC;

    __asm volatile ("fence");
    __asm volatile ("ecall"
              : "+r" (var0)
              : "r" (var1), "r" (var2), "r" (var3), "r" (var4), "r" (var5), "r" (var6), "r" (var7)
              : "memory");

    return var0;
}

psa_status_t tfm_psa_call_veneer(psa_handle_t handle,
                                 uint32_t ctrl_param,
                                 const psa_invec *in_vec,
                                 psa_outvec *out_vec)
{
    register uintptr_t var0 __asm ("a0") = (uintptr_t)(handle);
    register uintptr_t var1 __asm ("a1") = (uintptr_t)(ctrl_param);
    register uintptr_t var2 __asm ("a2") = (uintptr_t)(in_vec);
    register uintptr_t var3 __asm ("a3") = (uintptr_t)(out_vec);
    register uintptr_t var4 __asm ("a4") = (uintptr_t)(0);
    register uintptr_t var5 __asm ("a5") = (uintptr_t)(0);
    register uintptr_t var6 __asm ("a6") = (uintptr_t)(TFM_PSA_CALL_FUNCID);
    register uintptr_t var7 __asm ("a7") = (uintptr_t)SFCC_MAGIC;

    __asm volatile ("ecall"
              : "+r" (var0)
              : "r" (var1), "r" (var2), "r" (var3), "r" (var4), "r" (var5), "r" (var6), "r" (var7)
              : "memory");

    return var0;
}

psa_handle_t tfm_psa_connect_veneer(uint32_t sid, uint32_t version)
{
    register uintptr_t var0 __asm ("a0") = (uintptr_t)(sid);
    register uintptr_t var1 __asm ("a1") = (uintptr_t)(version);
    register uintptr_t var2 __asm ("a2") = (uintptr_t)(0);
    register uintptr_t var3 __asm ("a3") = (uintptr_t)(0);
    register uintptr_t var4 __asm ("a4") = (uintptr_t)(0);
    register uintptr_t var5 __asm ("a5") = (uintptr_t)(0);
    register uintptr_t var6 __asm ("a6") = (uintptr_t)(TFM_PSA_CONNECT_FUNCID);
    register uintptr_t var7 __asm ("a7") = (uintptr_t)SFCC_MAGIC;

    __asm volatile ("ecall"
              : "+r" (var0)
              : "r" (var1), "r" (var2), "r" (var3), "r" (var4), "r" (var5), "r" (var6), "r" (var7)
              : "memory");

    return var0;
}

void tfm_psa_close_veneer(psa_handle_t handle)
{
    register uintptr_t var0 __asm ("a0") = (uintptr_t)(handle);
    register uintptr_t var1 __asm ("a1") = (uintptr_t)(0);
    register uintptr_t var2 __asm ("a2") = (uintptr_t)(0);
    register uintptr_t var3 __asm ("a3") = (uintptr_t)(0);
    register uintptr_t var4 __asm ("a4") = (uintptr_t)(0);
    register uintptr_t var5 __asm ("a5") = (uintptr_t)(0);
    register uintptr_t var6 __asm ("a6") = (uintptr_t)(TFM_PSA_CLOSE_FUNCID);
    register uintptr_t var7 __asm ("a7") = (uintptr_t)SFCC_MAGIC;

    __asm volatile ("ecall"
              :
              : "r" (var0), "r" (var1), "r" (var2), "r" (var3), "r" (var4), "r" (var5), "r" (var6), "r" (var7)
              : "memory");
}
