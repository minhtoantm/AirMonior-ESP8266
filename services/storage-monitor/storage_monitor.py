#!/usr/bin/env python3
"""
Storage Monitor Service
Monitors database size and manages storage within 6GB limit
"""

import os
import sqlite3
import time
import shutil
from datetime import datetime, timedelta
from pathlib import Path
import logging

# Configuration
DATABASE_PATH = os.getenv("DATABASE_PATH", "/app/data/air_quality.db")
MAX_DATABASE_SIZE_GB = float(os.getenv("MAX_DATABASE_SIZE_GB", "6"))
STORAGE_WARNING_THRESHOLD_GB = float(os.getenv("STORAGE_WARNING_THRESHOLD_GB", "8"))
STORAGE_CHECK_INTERVAL = int(os.getenv("STORAGE_CHECK_INTERVAL", "3600"))
BACKUP_PATH = "/app/backups"
LOG_PATH = "/app/logs"

# Setup logging
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(levelname)s - %(message)s',
    handlers=[
        logging.FileHandler('/app/logs/storage_monitor.log'),
        logging.StreamHandler()
    ]
)
logger = logging.getLogger(__name__)

class StorageMonitor:
    def __init__(self):
        self.max_db_size_bytes = MAX_DATABASE_SIZE_GB * 1024 * 1024 * 1024
        self.warning_threshold_bytes = STORAGE_WARNING_THRESHOLD_GB * 1024 * 1024 * 1024
        
    def get_file_size(self, file_path: str) -> int:
        """Get file size in bytes"""
        try:
            return os.path.getsize(file_path)
        except OSError:
            return 0
    
    def get_directory_size(self, directory: str) -> int:
        """Get total size of directory in bytes"""
        total_size = 0
        try:
            for dirpath, dirnames, filenames in os.walk(directory):
                for filename in filenames:
                    filepath = os.path.join(dirpath, filename)
                    try:
                        total_size += os.path.getsize(filepath)
                    except OSError:
                        continue
        except OSError:
            pass
        return total_size
    
    def format_size(self, size_bytes: int) -> str:
        """Format bytes to human readable format"""
        for unit in ['B', 'KB', 'MB', 'GB', 'TB']:
            if size_bytes < 1024.0:
                return f"{size_bytes:.2f} {unit}"
            size_bytes /= 1024.0
        return f"{size_bytes:.2f} PB"
    
    def get_storage_stats(self) -> dict:
        """Get comprehensive storage statistics"""
        stats = {}
        
        # Database size
        db_size = self.get_file_size(DATABASE_PATH)
        stats['database_size_bytes'] = db_size
        stats['database_size_formatted'] = self.format_size(db_size)
        stats['database_usage_percent'] = (db_size / self.max_db_size_bytes) * 100
        
        # Backup directory size
        backup_size = self.get_directory_size(BACKUP_PATH)
        stats['backup_size_bytes'] = backup_size
        stats['backup_size_formatted'] = self.format_size(backup_size)
        
        # Log directory size
        log_size = self.get_directory_size(LOG_PATH)
        stats['log_size_bytes'] = log_size
        stats['log_size_formatted'] = self.format_size(log_size)
        
        # Total usage
        total_size = db_size + backup_size + log_size
        stats['total_size_bytes'] = total_size
        stats['total_size_formatted'] = self.format_size(total_size)
        stats['total_usage_percent'] = (total_size / self.warning_threshold_bytes) * 100
        
        # Available space on filesystem
        try:
            statvfs = os.statvfs(os.path.dirname(DATABASE_PATH))
            available_bytes = statvfs.f_frsize * statvfs.f_bavail
            stats['available_space_bytes'] = available_bytes
            stats['available_space_formatted'] = self.format_size(available_bytes)
        except OSError:
            stats['available_space_bytes'] = 0
            stats['available_space_formatted'] = "Unknown"
        
        return stats
    
    def get_database_record_count(self) -> dict:
        """Get record counts from database"""
        try:
            conn = sqlite3.connect(DATABASE_PATH)
            cursor = conn.cursor()
            
            # Get total records
            cursor.execute("SELECT COUNT(*) FROM environmental_readings")
            total_records = cursor.fetchone()[0]
            
            # Get records by time period
            now = datetime.now()
            
            # Last 24 hours
            yesterday = now - timedelta(days=1)
            cursor.execute(
                "SELECT COUNT(*) FROM environmental_readings WHERE timestamp >= ?",
                (yesterday,)
            )
            records_24h = cursor.fetchone()[0]
            
            # Last 30 days
            month_ago = now - timedelta(days=30)
            cursor.execute(
                "SELECT COUNT(*) FROM environmental_readings WHERE timestamp >= ?",
                (month_ago,)
            )
            records_30d = cursor.fetchone()[0]
            
            # Oldest record
            cursor.execute(
                "SELECT MIN(timestamp) FROM environmental_readings"
            )
            oldest_record = cursor.fetchone()[0]
            
            conn.close()
            
            return {
                'total_records': total_records,
                'records_24h': records_24h,
                'records_30d': records_30d,
                'oldest_record': oldest_record,
                'estimated_years_of_data': total_records / (365 * 24 * 12) if total_records > 0 else 0  # Assuming 12 records/hour
            }
            
        except Exception as e:
            logger.error(f"Error getting database stats: {e}")
            return {}
    
    def cleanup_old_data(self, target_size_bytes: int):
        """Remove old data to reach target size"""
        try:
            conn = sqlite3.connect(DATABASE_PATH)
            cursor = conn.cursor()
            
            # Calculate how many days of data to keep
            current_size = self.get_file_size(DATABASE_PATH)
            if current_size <= target_size_bytes:
                logger.info("Database size is within limits, no cleanup needed")
                return
            
            # Get oldest records first
            cursor.execute("""
                SELECT COUNT(*) as count, 
                       MIN(timestamp) as oldest,
                       MAX(timestamp) as newest
                FROM environmental_readings
            """)
            
            result = cursor.fetchone()
            total_records, oldest, newest = result
            
            if not oldest or not newest:
                logger.warning("No data found for cleanup")
                return
            
            # Calculate target record count (rough estimate)
            size_reduction_ratio = target_size_bytes / current_size
            target_records = int(total_records * size_reduction_ratio * 0.9)  # 90% of target for safety
            records_to_delete = total_records - target_records
            
            if records_to_delete <= 0:
                logger.info("No records need to be deleted")
                return
            
            logger.info(f"Cleaning up {records_to_delete} old records to reduce database size")
            
            # Delete oldest records
            cursor.execute("""
                DELETE FROM environmental_readings 
                WHERE id IN (
                    SELECT id FROM environmental_readings 
                    ORDER BY timestamp ASC 
                    LIMIT ?
                )
            """, (records_to_delete,))
            
            deleted_count = cursor.rowcount
            conn.commit()
            
            # Vacuum database to reclaim space
            logger.info("Vacuuming database to reclaim space...")
            cursor.execute("VACUUM")
            conn.commit()
            conn.close()
            
            new_size = self.get_file_size(DATABASE_PATH)
            logger.info(f"Cleanup complete: deleted {deleted_count} records")
            logger.info(f"Database size: {self.format_size(current_size)} → {self.format_size(new_size)}")
            
        except Exception as e:
            logger.error(f"Error during cleanup: {e}")
    
    def monitor_storage(self):
        """Main monitoring loop"""
        logger.info("Starting storage monitoring")
        logger.info(f"Max database size: {self.format_size(self.max_db_size_bytes)}")
        logger.info(f"Warning threshold: {self.format_size(self.warning_threshold_bytes)}")
        
        while True:
            try:
                stats = self.get_storage_stats()
                db_stats = self.get_database_record_count()
                
                # Log current status
                logger.info(f"Storage Status:")
                logger.info(f"  Database: {stats['database_size_formatted']} ({stats['database_usage_percent']:.1f}% of limit)")
                logger.info(f"  Backups: {stats['backup_size_formatted']}")
                logger.info(f"  Logs: {stats['log_size_formatted']}")
                logger.info(f"  Total: {stats['total_size_formatted']} ({stats['total_usage_percent']:.1f}% of warning threshold)")
                logger.info(f"  Available: {stats['available_space_formatted']}")
                
                if db_stats:
                    logger.info(f"Database Records:")
                    logger.info(f"  Total: {db_stats['total_records']:,}")
                    logger.info(f"  Last 24h: {db_stats['records_24h']:,}")
                    logger.info(f"  Estimated years: {db_stats['estimated_years_of_data']:.1f}")
                
                # Check if cleanup is needed
                if stats['database_size_bytes'] > self.max_db_size_bytes:
                    logger.warning(f"Database size exceeds limit! Starting cleanup...")
                    target_size = int(self.max_db_size_bytes * 0.8)  # Clean to 80% of limit
                    self.cleanup_old_data(target_size)
                
                # Check total storage warning
                if stats['total_size_bytes'] > self.warning_threshold_bytes:
                    logger.warning(f"Total storage usage exceeds warning threshold!")
                
                # Sleep until next check
                time.sleep(STORAGE_CHECK_INTERVAL)
                
            except Exception as e:
                logger.error(f"Error in monitoring loop: {e}")
                time.sleep(60)  # Wait 1 minute before retrying

def main():
    monitor = StorageMonitor()
    monitor.monitor_storage()

if __name__ == "__main__":
    main()
