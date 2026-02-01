# 1. ROS 2 Humble 베이스 이미지 사용
FROM osrf/ros:humble-desktop

# 2. 필수 도구 및 종속성 설치
RUN apt-get update && apt-get install -y \
    python3-pip \
    python3-colcon-common-extensions \
    git \
    vim \
    tmux \
    && rm -rf /var/lib/apt/lists/*

# 3. ACP-Bridge를 위한 Python 라이브러리 (Pydantic 등)
RUN pip3 install pydantic

# 4. 워킹 디렉토리 설정
WORKDIR /ros2_ws

# 5. 진입점 설정 (ROS 환경 자동 소싱)
RUN echo "source /opt/ros/humble/setup.bash" >> ~/.bashrc