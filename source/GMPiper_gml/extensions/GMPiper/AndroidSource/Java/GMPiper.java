package ${YYAndroidPackageName};

import com.gamemaker.piper.GMPiperEngine;

// The piper_* functions are C++ (GMPiperInternal calls them). This class only gives the C++ side the app's included
// files and its folder.
public final class GMPiper extends GMPiperInternal {
    public GMPiper() {
        GMPiperEngine.attach(RunnerActivity.CurrentActivity);
    }
}
