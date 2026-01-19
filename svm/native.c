#include <stdio.h>
#include "../memory/MEM.h"
#include "svm.h"

static SVM_Value native_print(SVM_VirtualMachine* svm, SVM_Value* values, int arg_count) {
    SVM_Value v;
    v.ival = 0;

    // 引数がない場合は改行のみ
    if (arg_count == 0) {
        printf("\n");
        return v;
    }

    // 全引数を空白区切りで出力
    for (int i = 0; i < arg_count; ++i) {
        if (i > 0) printf(" ");
        printf("%d", values[i].ival);
    }
    printf("\n");

    return v;
}

void add_native_functions(SVM_VirtualMachine* svm) {
    // 可変長引数対応: 大きな値を設定（実際の引数数はスタックから取得される）
    svm_add_native_function(svm, native_print, "print", 100);
}






