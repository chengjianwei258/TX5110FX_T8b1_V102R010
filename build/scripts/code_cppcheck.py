import subprocess
import xml.etree.ElementTree as ET
import os
import sys
import argparse
from pathlib import Path

def check_and_install_cppcheck():
    """检查cppcheck是否存在，若不存在则自动安装"""
    try:
        # 检查cppcheck是否存在[1,4,5](@ref)
        result = subprocess.run(
            ["cppcheck", "--version"],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True
        )
        print(f"✅ cppcheck已安装，版本: {result.stdout.strip()}")
        return True
    except FileNotFoundError:
        print("❌ cppcheck未安装，正在自动安装...")
        try:
            # 通过apt安装cppcheck[1,5](@ref)
            subprocess.run(
                ["sudo", "apt", "install", "-y", "cppcheck"],
                check=True
            )
            print("✅ cppcheck安装成功！")
            return True
        except subprocess.CalledProcessError as e:
            print(f"❌ 安装失败: {e}")
            sys.exit(1)


def run_cppcheck_and_analyze(check_dir, raw_exclude_paths):
    """
    执行Cppcheck扫描并分析结果，发现error/warning时退出
    :param check_dir: 检查目录（绝对路径）
    :param raw_exclude_paths: 原始排除路径列表
    """
    # 为排除路径添加checkDir前缀
    exclude_args = []
    for path in raw_exclude_paths:
        # 移除可能的引号和空格
        clean_path = path.replace('"', '').replace("'", "").strip()
        # 拼接完整路径
        full_path = os.path.join(check_dir, clean_path)
        exclude_args.extend(["-i", full_path])
    
    # 构建Cppcheck命令
    command = [
        "cppcheck",
        "--enable=all",
        *exclude_args,
        check_dir,
        "-q",
        "--xml",
        "--xml-version=2"
    ]
    check_and_install_cppcheck()
    try:
        # 执行命令并捕获输出
        print(f"执行Cppcheck命令: {' '.join(command)}")
        result = subprocess.run(
            command,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            check=False
        )
        
        # 写入XML报告
        with open("cppcheck.xml", "w") as f:
            f.write(result.stdout)
        
        # 解析XML报告
        print("解析Cppcheck报告...")
        tree = ET.parse("cppcheck.xml")
        root = tree.getroot()
        
        errors_found = []
        for error in root.findall('.//error'):
            severity = error.get('severity', '').lower()
            if severity in ['error', 'warning']:
                err_data = {
                    'id': error.get('id'),
                    'severity': severity.upper(),
                    'msg': error.get('msg'),
                    'locations': [f"{loc.get('file')}:{loc.get('line')}" 
                                 for loc in error.findall('location')]
                }
                errors_found.append(err_data)
        
        # 处理扫描结果
        if errors_found:
            print("⛔ 发现严重静态代码问题：")
            for i, err in enumerate(errors_found, 1):
                print(f"\n{i}. [{err['severity']}] {err['id']}")
                print(f"   📝 {err['msg']}")
                print(f"   📍 位置: {', '.join(err['locations'])}")
            sys.exit(1)  # 发现错误/警告时退出
        else:
            print("✅ 未发现error/warning级别问题")
            sys.exit(0)  # 正常退出
    
    except ET.ParseError as e:
        print(f"XML解析失败: {str(e)}")
        sys.exit(2)
    except Exception as e:
        print(f"执行错误: {str(e)}")
        sys.exit(3)

if __name__ == "__main__":
    # 定义原始排除路径列表（无需前缀）
    raw_exclude_paths = [
        "mpp/common/omxc/src/gpu/gpu_comm",
        "mpp/common/omxc/src/gpu/simulation",
        "mpp/common/omxc/src/vpu/extra/dt52/jdk",
        "mpp/common/omxc/src/vpu/extra/dt52/vdk",
        "algstore",
        "drm",
        "ffmpeg",
        "gdc",
        "gpu",
        "isp",
        "jpeg",
        "live555",
        "rtsp-server-gd",
        "ssl",
        "vpu",
        "trp/rne",
        "drv/usb_wifi"
    ]
    
    # 配置命令行参数解析[6,7,8,9,10,11](@ref)
    parser = argparse.ArgumentParser(
        description="执行Cppcheck静态代码分析",
        formatter_class=argparse.ArgumentDefaultsHelpFormatter
    )
    parser.add_argument(
        "-d", "--check-dir",
        type=str,
        default=os.getcwd(),
        help="扫描目录路径（相对或绝对路径）"
    )
    args = parser.parse_args()
    
    # 处理路径并验证存在性
    check_dir = os.path.abspath(args.check_dir)
    if not os.path.exists(check_dir):
        print(f"❌ 错误：扫描目录不存在 - {check_dir}")
        sys.exit(4)
    print(f"扫描目录 - {check_dir}")
    
    # 执行扫描
    run_cppcheck_and_analyze(check_dir, raw_exclude_paths)