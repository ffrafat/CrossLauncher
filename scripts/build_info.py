#!/usr/bin/env python3
"""
Build info script for CrossLauncher
Generates version information during build
"""
import subprocess
import datetime

def get_git_info():
    """Get git branch and commit info"""
    try:
        branch = subprocess.check_output(
            ['git', 'rev-parse', '--abbrev-ref', 'HEAD'],
            cwd='.'
        ).decode('utf-8').strip()
        
        commit = subprocess.check_output(
            ['git', 'rev-parse', '--short', 'HEAD'],
            cwd='.'
        ).decode('utf-8').strip()
        
        return branch, commit
    except:
        return "unknown", "unknown"

def main():
    branch, commit = get_git_info()
    build_date = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    
    print(f"CrossLauncher Build Info:")
    print(f"  Branch: {branch}")
    print(f"  Commit: {commit}")
    print(f"  Date: {build_date}")

if __name__ == '__main__':
    main()
