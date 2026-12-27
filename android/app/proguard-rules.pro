# Keep libtorrent4j JNI & SWIG classes intact under R8
-keep class org.libtorrent4j.** { *; }
-dontwarn org.libtorrent4j.**

# Keep Kotlinx Serialization models
-keepattributes *Annotation*, InnerClasses
-dontnote kotlinx.serialization.AnnotationsKt
-keepclassmembers class kotlinx.serialization.json.** {
    *** Companion;
}
-keepclasseswithmembers class kotlinx.serialization.json.** {
    kotlinx.serialization.KSerializer serializer(...);
}
-keep,includedescriptorclasses class io.github.ish4ra.qvanta.**$$serializer { *; }
-keepclassmembers class io.github.ish4ra.qvanta.** {
    *** Companion;
}
-keepclasseswithmembers class io.github.ish4ra.qvanta.** {
    kotlinx.serialization.KSerializer serializer(...);
}

# OkHttp optional platform classes
-dontwarn org.conscrypt.**
-dontwarn org.bouncycastle.**
-dontwarn org.openjsse.**
