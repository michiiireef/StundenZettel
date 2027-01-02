plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "de.frostfutter.app"
    compileSdk = 34

    defaultConfig {
        applicationId = "de.frostfutter.app"
        minSdk = 26
        targetSdk = 34
        versionCode = 23
        versionName = "1.3.16"
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            // Zum Selbstinstallieren mit dem Debug-Schlüssel signieren
            signingConfig = signingConfigs.getByName("debug")
        }
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions {
        jvmTarget = "17"
    }
}

// WebView, NSD (mDNS), JobScheduler und Benachrichtigungen sind Teil von Android.

dependencies {
    // nur für die Unit-Tests (Jebao-Protokoll); nicht in der App enthalten
    testImplementation("junit:junit:4.13.2")
    testImplementation("org.json:json:20240303")
}
