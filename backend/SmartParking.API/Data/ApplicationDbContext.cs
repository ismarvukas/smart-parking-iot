
using Microsoft.EntityFrameworkCore;
using SmartParking.API.Models;

namespace SmartParking.API.Data
{
    public class ApplicationDbContext : DbContext
    {
        public ApplicationDbContext(DbContextOptions<ApplicationDbContext> options)
            : base(options)
        {
        }

        public DbSet<ParkingPlace> ParkingPlaces { get; set; }
        public DbSet<ParkingHistory> ParkingHistories { get; set; }

    }
}
