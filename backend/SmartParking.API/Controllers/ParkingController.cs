using Microsoft.AspNetCore.Mvc;
using Microsoft.EntityFrameworkCore;
using SmartParking.API.Data;
using SmartParking.API.Models;

namespace SmartParking.API.Controllers
{
    [ApiController]
    [Route("api/[controller]")]
    public class ParkingController : ControllerBase
    {
        private readonly ApplicationDbContext _context;
        private static bool _otvoriRampuZahtjev = false;

        public ParkingController(ApplicationDbContext context)
        {
            _context = context;
        }

        [HttpGet]
        public async Task<IActionResult> GetAll()
        {
            var parkingPlaces = await _context.ParkingPlaces.ToListAsync();
            return Ok(parkingPlaces);
        }

        [HttpPut("{id}/status")]
        public async Task<IActionResult> UpdateStatus(int id, [FromBody] bool isOccupied)
        {
            var parking = await _context.ParkingPlaces
                .FirstOrDefaultAsync(p => p.Id == id);

            if (parking == null)
            {
                return NotFound("Parking mjesto ne postoji.");
            }

            if (parking.IsOccupied != isOccupied)
            {
                parking.IsOccupied = isOccupied;

                var history = new ParkingHistory
                {
                    ParkingPlaceId = parking.Id,
                    IsOccupied = isOccupied,
                    ChangedAt = DateTime.UtcNow
                };

                _context.ParkingHistories.Add(history);
                await _context.SaveChangesAsync();
            }

            return Ok(parking);
        }

        

        [HttpPost("rampa/otvori")]
        public IActionResult ZatraziOtvaranjeRampe()
        {
            _otvoriRampuZahtjev = true;
            return Ok(new { poruka = "Komanda za rampu poslana." });
        }

        [HttpGet("rampa/status")]
        public IActionResult ProvjeriRampu()
        {
            if (_otvoriRampuZahtjev)
            {
                _otvoriRampuZahtjev = false;
                return Ok(new { otvori = true });
            }
            return Ok(new { otvori = false });
        }

        // private static bool _bljesniDiodaZahtjev = false;

        //     [HttpPost("dioda/bljesni")]
        //     public IActionResult ZatraziBljeskanje()
        //     {
        //         _bljesniDiodaZahtjev = true;
        //         return Ok();
        //     }

        //     [HttpGet("dioda/status")]
        //     public IActionResult ProvjeriDiodu()
        //     {
        //         if (_bljesniDiodaZahtjev)
        //         {
        //             _bljesniDiodaZahtjev = false;
        //             return Ok(new { bljesni = true });
        //         }
        //         return Ok(new { bljesni = false });
        //     }

        

    }
}