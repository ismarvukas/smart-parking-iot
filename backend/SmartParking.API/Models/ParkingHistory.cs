
namespace SmartParking.API.Models
{
    public class ParkingHistory
    {
        public int Id { get; set; }

        public int ParkingPlaceId { get; set; }

        public ParkingPlace ParkingPlace { get; set; } = null!;

        public bool IsOccupied { get; set; }

        public DateTime ChangedAt { get; set; }
    }
}
