import os

Import("env")

script_dir = env.Dir(".").abspath
mock_src = os.path.join(script_dir, "ai_messy_mocks.cpp")
mock_obj = env.Object(
    target=os.path.join("$BUILD_DIR", "mocks", "ai_messy_mocks.o"),
    source=mock_src,
)

env.Depends("$BUILD_DIR/${PROGNAME}$PROGSUFFIX", mock_obj)
env.Append(LINKFLAGS=[env.GetBuildPath(mock_obj)])