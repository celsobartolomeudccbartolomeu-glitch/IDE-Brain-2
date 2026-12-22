// ============================================================
// Brain Language v1.14b - Ponte JNI para Kotlin (Android NDK)
// (c) 2026 Celso Bartolomeu. Todos os direitos reservados.
// Identificação: BRAIN-CB-95F3EFD4F2E14FAA
//
// Lado Kotlin (ficheiro com/example/brain/BrainNative.kt):
//
//   package com.example.brain
//   object BrainNative {
//       init { System.loadLibrary("brain") }
//       external fun executar(codigo: String, entradas: String?, pastaBase: String, limiteSeg: Double): String
//       external fun validar(codigo: String): String
//       external fun versao(): String
//   }
//
// Se mudar o pacote ou o nome da classe, mude também os nomes das funções abaixo
// (Java_<pacote_com_underscores>_<Classe>_<metodo>).
// ============================================================

#include <jni.h>
#include <string>
#include "brain_interp.hpp"

namespace {
std::string jstr(JNIEnv* env, jstring s) {
    if (s == nullptr) return {};
    const char* c = env->GetStringUTFChars(s, nullptr);
    std::string out = (c != nullptr) ? c : "";
    if (c != nullptr) env->ReleaseStringUTFChars(s, c);
    return out;
}
jstring para_jstring(JNIEnv* env, char* texto) {
    jstring r = env->NewStringUTF(texto != nullptr ? texto : "");
    brain_libertar(texto);
    return r;
}
} // namespace

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_brain_BrainNative_executar(JNIEnv* env, jobject, jstring codigo, jstring entradas,
                                            jstring pasta_base, jdouble limite_seg) {
    std::string c = jstr(env, codigo);
    std::string e = jstr(env, entradas);
    std::string p = jstr(env, pasta_base);
    return para_jstring(env, brain_executar(c.c_str(), entradas ? e.c_str() : nullptr, p.c_str(),
                                            static_cast<double>(limite_seg), nullptr));
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_brain_BrainNative_validar(JNIEnv* env, jobject, jstring codigo) {
    std::string c = jstr(env, codigo);
    return para_jstring(env, brain_validar(c.c_str()));
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_example_brain_BrainNative_versao(JNIEnv* env, jobject) {
    return env->NewStringUTF(brain_versao());
}
