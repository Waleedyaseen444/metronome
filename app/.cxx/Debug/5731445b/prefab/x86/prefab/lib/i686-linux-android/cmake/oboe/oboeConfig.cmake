if(NOT TARGET oboe::oboe)
add_library(oboe::oboe SHARED IMPORTED)
set_target_properties(oboe::oboe PROPERTIES
    IMPORTED_LOCATION "C:/Users/Waleed Yaseen/.gradle/caches/transforms-3/e5338654a09d61887e58e5b18b7477ab/transformed/oboe-1.8.1/prefab/modules/oboe/libs/android.x86/liboboe.so"
    INTERFACE_INCLUDE_DIRECTORIES "C:/Users/Waleed Yaseen/.gradle/caches/transforms-3/e5338654a09d61887e58e5b18b7477ab/transformed/oboe-1.8.1/prefab/modules/oboe/include"
    INTERFACE_LINK_LIBRARIES ""
)
endif()

